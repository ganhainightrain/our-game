// =====================================================================
//  map.cpp —— 地图与整合（A 部分）
//
//  【负责人】A
//
//  读这个文件的最好顺序（和我当初写它的顺序一样）：
//    第 3 节  GameMap::FillFromLines  —— 一张地图是怎么变成内存里的数据的
//    第 4 节  查询三件套 TileAt/IsSolid/IsOneWay —— 全世界都靠它
//    第 6 节  渲染积木               —— 画面是怎么一格一格画出来的
//    第 7 节  RunGame                —— 把所有人写的模块串成一个能玩的循环
//
//  一条贯穿全文件的原则：**地图层不认识玩家，也不认识键盘**。
//  它只回答"这一格是什么"、"哪颗宝石被吃掉了"、
//  "这个盒子有没有踩到出口"。谁来问、问完之后干什么，都不关它的事。
//  所以整合层（RunGame）可以随便换、C 可以把渲染全重做一个好看的，
//  地图这一层一行都不用改。
// =====================================================================
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS     // 我们要用 strlen / snprintf

// windows.h 必须排在所有 C++ 头的最前面：
// 它里面有全局的 byte，而只要有人在它之前写了 using namespace std，
// std::byte 就会和它撞车，报 "C2872: byte 不明确的符号"。
#include <windows.h>
#pragma comment(lib, "user32.lib")   // GetAsyncKeyState / SetConsoleTitle 在这里

#include "map.h"

#include "player.h"     // B 的玩家（整合时要用）
#include "tuning.h"     // B 的 STEP / PLAYER_H

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace std;

// =====================================================================
//  1. 内置地图：万一 data\level1.txt 丢了，游戏还能跑起来
//     这是手绘的 18 行 × 83 列，每一行必须是 83 个字符，否则 GameMap 会拒绝它
// =====================================================================
static const char* BUILTIN[MAP_H] = {
    "###################################################################################",
    "#.................................................................................#",
    "#.................................................................................#",
    "#.................................................................................#",
    "#.................................................................................#",
    "#.................................................................................#",
    "#.......................f.........................................................#",
    "#.................................................................................#",
    "#.................................................................................#",
    "#.......................o.......o.................................................#",
    "#.....................=====...=====...............................................#",
    "#.................o...................o...........................................#",
    "#...............=====...............=====.........................................#",
    "#...........o.....................................................................#",
    "#.........=====...................................................................#",
    "#...@........g..............g...............o.....g.............................E.#",
    "###################################################################################",
    "###################################################################################",
};

// =====================================================================
//  2. 颜色与帧缓冲
//
//  为什么要有帧缓冲：每个字符都直接 cout 的话，一帧要写上万次，
//  屏幕会闪。先把整帧拼进内存，最后一次性 write 出去，才是"不闪"的关键。
// =====================================================================
enum {
    C_NONE = 0, C_WALL, C_PLAT, C_PLAYER, C_ENEMY,
    C_FLY, C_GEM, C_EXIT, C_HUD, C_WARN
};

// 每一项是 ANSI 颜色码：90 灰 37 白 96 亮青 91 亮红 95 亮紫 93 亮黄 92 亮绿 97 亮白
static const char* COL[10] = {
    "0", "90", "37", "96", "91", "95", "93", "92", "97", "93"
};

static const int HUD_ROWS = 4;
static const int ROWS = VIEW_H + HUD_ROWS;   // 18 行画面 + 4 行 HUD = 22
static const int COLS = VIEW_W * 2;          // 80 列

static char          gFb[ROWS][COLS];
static unsigned char gFc[ROWS][COLS];

static void ClearFb()
{
    for (int y = 0; y < ROWS; ++y)
        for (int x = 0; x < COLS; ++x) { gFb[y][x] = ' '; gFc[y][x] = C_NONE; }
}

// 往画布上写一个字符。屏幕外的坐标安静丢弃 —— 这一行省掉了无数处 if
static void Put(int x, int y, char ch, int color)
{
    if (x < 0 || x >= COLS || y < 0 || y >= ROWS) return;
    gFb[y][x] = ch;
    gFc[y][x] = (unsigned char)color;
}

static void DrawText(int row, const char* s, int color)
{
    if (row < 0 || row >= ROWS) return;
    for (int i = 0; s[i] && i < COLS; ++i) Put(i, row, s[i], color);
}

// 整帧拼成一个字符串，一次写出
static void FlushFb()
{
    static string out;
    out.clear();
    out.reserve(ROWS * COLS * 6);
    out += "\x1b[H";                        // 光标回到左上角（而不是清屏，清屏会闪）

    for (int y = 0; y < ROWS; ++y)
    {
        int cur = -1;
        for (int x = 0; x < COLS; ++x)
        {
            int c = gFc[y][x];
            if (c != cur)                   // 只有颜色真的变了才发转义码
            {
                out += "\x1b[";
                out += COL[c];
                out += "m";
                cur = c;
            }
            out += gFb[y][x];
        }
        out += "\x1b[0m\r\n";
    }
    fwrite(out.data(), 1, out.size(), stdout);
    fflush(stdout);
}

// =====================================================================
//  3. GameMap：构造与载入
// =====================================================================
GameMap::GameMap()
{
    for (int y = 0; y < MAP_H; ++y)
        for (int x = 0; x < MAP_W; ++x)
            grid_[y][x] = '.';
    for (int y = 0; y < MAP_H; ++y) grid_[y][MAP_W] = '\0';
}

// 从 18 行字符串造地图。步骤和 D 的 LevelLoader 完全一致：
//   ① 先校验（行数/行宽/非法字符/出生点个数）——校验不过，一个字符都不填
//   ② 再抽实体（o g f @ 从地形里拿出来，格子变回 '.'）
// 这样"半成品数据"永远不会流进游戏。
bool GameMap::FillFromLines(const vector<string>& lines, string& err)
{
    // ---- ① 校验 ----
    LevelChecker checker(MAP_W, MAP_H);
    vector<LevelError> errs;
    checker.Check(lines, errs);
    if (CountFatal(errs) > 0)
    {
        err = FormatErrors(errs);
        return false;
    }

    // ---- ② 拷贝地形 + 抽实体 ----
    w_ = MAP_W;
    h_ = MAP_H;
    gems_.clear();
    enemies_.clear();
    exitCount_ = 0;
    spawnX_ = 2;
    spawnY_ = 15;

    for (int y = 0; y < MAP_H; ++y)
    {
        for (int x = 0; x < MAP_W; ++x)
        {
            char c = lines[y][x];
            grid_[y][x] = c;

            if (c == '@')
            {
                spawnX_ = x;
                spawnY_ = y;
                grid_[y][x] = '.';          // 出生点只是个标记，不是地形
            }
            else if (c == 'o')
            {
                ClassicGem g;
                g.x = x;
                g.y = y;
                g.taken = false;
                gems_.push_back(g);
                grid_[y][x] = '.';
            }
            else if (c == 'g' || c == 'f')
            {
                ClassicEnemy e;
                e.kind = c;
                e.x = (float)x;
                e.y = (float)y;
                e.baseY = (float)y;
                e.dir = (x % 2 == 0) ? 1 : -1;   // 左右错开，画面不呆板
                enemies_.push_back(e);
                grid_[y][x] = '.';
            }
            else if (c == 'E')
            {
                ++exitCount_;                // 出口留在地形里，渲染时直接看得到
            }
        }
        grid_[y][MAP_W] = '\0';
    }

    BuildView();
    return true;
}

void GameMap::BuildView()
{
    rowPtrs_.clear();
    rowPtrs_.reserve(MAP_H);
    for (int y = 0; y < MAP_H; ++y) rowPtrs_.push_back(grid_[y]);

    view_.w = w_;
    view_.h = h_;
    view_.rows = rowPtrs_.data();       // 指向我们自己维护的指针表
}

// 读文件。读不到就退回内置地图，并告诉调用方原因。
bool GameMap::Load(const string& path, string& err)
{
    if (!path.empty())
    {
        LevelLoader loader(MAP_W, MAP_H);
        LevelData lv;
        vector<LevelError> errs;
        if (loader.Load(path, lv, errs) && lv.Usable())
        {
            // LevelData 里实体已经抽好、行也校验过了，直接搬进自己的数组
            w_ = lv.w;
            h_ = lv.h;
            gems_.clear();
            enemies_.clear();
            exitCount_ = lv.exitCount;
            spawnX_ = lv.spawnX;
            spawnY_ = lv.spawnY;

            for (int y = 0; y < MAP_H; ++y)
            {
                for (int x = 0; x < MAP_W; ++x)
                    grid_[y][x] = (x < (int)lv.rows[y].size()) ? lv.rows[y][x] : '.';
                grid_[y][MAP_W] = '\0';
            }

            for (size_t i = 0; i < lv.gems.size(); ++i)
            {
                ClassicGem g;
                g.x = lv.gems[i].x;
                g.y = lv.gems[i].y;
                g.taken = false;
                gems_.push_back(g);
            }
            for (size_t i = 0; i < lv.enemies.size(); ++i)
            {
                ClassicEnemy e;
                e.kind = lv.enemies[i].kind;
                e.x = (float)lv.enemies[i].x;
                e.y = (float)lv.enemies[i].y;
                e.baseY = (float)e.y;
                e.dir = (i % 2 == 0) ? 1 : -1;
                enemies_.push_back(e);
            }

            BuildView();
            err = "已载入 " + path;
            return true;
        }

        // 文件在、但内容有错：把 D 的校验报告原样带出去，方便定位
        err = "地图文件有问题：" + FormatErrors(errs);
    }
    else
    {
        err = "没有指定地图文件";
    }

    // 退路：内置地图
    string err2;
    if (LoadBuiltIn(err2)) return true;
    err += "；内置地图也不可用：" + err2;
    return false;
}

bool GameMap::LoadBuiltIn(string& err)
{
    vector<string> lines;
    for (int y = 0; y < MAP_H; ++y) lines.push_back(string(BUILTIN[y]));
    return FillFromLines(lines, err);
}

// =====================================================================
//  4. 查询三件套
//
//  越界一律当墙 —— 这是玩家飞不出地图的根本保证，也是物理层敢"闭着眼睛
//  往前走"的前提：它不用自己判断边界，问地图就行。
// =====================================================================
char GameMap::TileAt(int x, int y) const
{
    if (x < 0 || y < 0 || x >= w_ || y >= h_) return '#';
    return grid_[y][x];
}

bool GameMap::IsSolid(int x, int y) const { return TileAt(x, y) == '#'; }
bool GameMap::IsOneWay(int x, int y) const { return TileAt(x, y) == '='; }

int GameMap::GemLeft() const
{
    int n = 0;
    for (size_t i = 0; i < gems_.size(); ++i)
        if (!gems_[i].taken) ++n;
    return n;
}

// 吃宝石：玩家盒子（B 的物理盒，比贴图窄一点的那一个）和宝石格子有交集就算吃到
int GameMap::CollectGems(float x, float y, float w, float h)
{
    int got = 0;
    for (size_t i = 0; i < gems_.size(); ++i)
    {
        ClassicGem& g = gems_[i];
        if (g.taken) continue;
        if (AabbOverlap(x, y, w, h, (float)g.x, (float)g.y, 1.0f, 1.0f))
        {
            g.taken = true;
            ++got;
        }
    }
    return got;
}

// 敌人更新
//   'g' 巡逻：走到墙边、或者前面是悬崖就转身 —— 不掉坑是它的基本修养
//   'f' 飞行：横着来回飞，同时用正弦上下浮动，穿墙不受限制
void GameMap::UpdateEnemies(float dt, float gravitySpeed)
{
    (void)gravitySpeed;
    for (size_t i = 0; i < enemies_.size(); ++i)
    {
        ClassicEnemy& e = enemies_[i];
        e.t += dt;

        if (e.kind == 'g')
        {
            float nx = (float)e.x + e.dir * 3.0f * dt;      // 3 格/秒
            // 看"身体前沿"那一格：向右走就看右边沿，向左走就看左边沿
            int probeX = (e.dir > 0) ? (int)floor(nx + 0.99f) : (int)floor(nx);
            bool blocked = IsSolid(probeX, (int)floor(e.y));
            bool cliff = !IsSolid(probeX, (int)floor(e.y) + 1) && !IsOneWay(probeX, (int)floor(e.y) + 1);
            if (blocked || cliff) { e.dir = -e.dir; continue; }
            e.x = nx;
        }
        else // 'f'
        {
            float nx = (float)e.x + e.dir * 2.5f * dt;
            int probeX = (e.dir > 0) ? (int)floor(nx + 0.99f) : (int)floor(nx);
            if (IsSolid(probeX, (int)floor(e.y))) { e.dir = -e.dir; }
            else { e.x = nx; }

            // 上下浮动：幅度 1.5 格，周期约 3 秒
            e.y = e.baseY + sinf(e.t * 2.0f) * 1.5f;
        }
    }
}

// 踩到出口了吗？注意：宝石没吃完的时候出口不认 —— 这是关卡设计上的"锁"
bool GameMap::AtExit(float x, float y, float w, float h) const
{
    if (GemLeft() > 0) return false;

    int x0 = (int)floor(x), x1 = (int)floor(x + w - 0.001f);
    int y0 = (int)floor(y), y1 = (int)floor(y + h - 0.001f);
    for (int ty = y0; ty <= y1; ++ty)
        for (int tx = x0; tx <= x1; ++tx)
            if (TileAt(tx, ty) == 'E') return true;
    return false;
}

// =====================================================================
//  5. 摄像机
//
//  屏幕只有 40 格宽，地图有 83 格，所以镜头必须跟着人走。
//  规则很简单：让人尽量待在屏幕中间；到了地图边缘就停住（不露出黑边）。
// =====================================================================
struct Camera {
    int left = 0;
    int top  = 0;

    void Follow(float px, float py)
    {
        int x = (int)floor(px) - VIEW_W / 2;
        int y = (int)floor(py) - VIEW_H / 2;
        // 夹在两个边界之间：Clamp(x, 0, MAP_W - VIEW_W)
        if (x < 0) x = 0;
        if (x > MAP_W - VIEW_W) x = MAP_W - VIEW_W;
        if (y < 0) y = 0;
        if (y > MAP_H - VIEW_H) y = MAP_H - VIEW_H;
        left = x;
        top  = y;
    }
};

// =====================================================================
//  6. 渲染积木
//
//  画面 = 地形（底色）→ 宝石 → 敌人 → 玩家 → HUD（盖在最上面）。
//  这个顺序就是"谁该挡住谁"的答案。
// =====================================================================
static void DrawWorld(const GameMap& map, const Camera& cam)
{
    for (int sy = 0; sy < VIEW_H; ++sy)
    {
        int ty = cam.top + sy;
        for (int sx = 0; sx < VIEW_W; ++sx)
        {
            int tx = cam.left + sx;
            char c = map.TileAt(tx, ty);

            char ch = ' ';
            int  color = C_NONE;
            switch (c)
            {
            case '#': ch = '#';    color = C_WALL;   break;
            case '=': ch = '=';    color = C_PLAT;   break;
            case 'E': ch = 'E';    color = C_EXIT;   break;
            default:  ch = ' ';    color = C_NONE;   break;
            }
            // 每格写两遍：终端字符是 1:2 的长方形，写两遍比例才接近正方形
            Put(sx * 2, sy, ch, color);
            Put(sx * 2 + 1, sy, ch, color);
        }
    }
}

// 把一个"格坐标"的实体画到屏幕上（实体是浮点位置，取整到格）
static void DrawEntity(const Camera& cam, int tx, int ty, char ch, int color)
{
    int sx = tx - cam.left;
    int sy = ty - cam.top;
    if (sx < 0 || sx >= VIEW_W || sy < 0 || sy >= VIEW_H) return;   // 屏幕外不画
    Put(sx * 2, sy, ch, color);
    Put(sx * 2 + 1, sy, ch, color);
}

// =====================================================================
//  7. RunsGame 用到的输入
//
//  为什么不在这里读 conio：
//    物理是 60 次/秒的固定步长，键盘事件却是不定时的。
//    所以每帧只"采样"一次按键状态，翻译成 B 的 Input 结构，
//    由它去决定这一帧怎么动。输入和物理就这样解耦了。
// =====================================================================
static Input ReadInput(bool& quit, bool& restart)
{
    Input in{};

    // GetAsyncKeyState 返回值的最高位是 1 表示"正按着"
    auto down = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };

    in.left       = down('A') || down(VK_LEFT);
    in.right      = down('D') || down(VK_RIGHT);
    in.jumpHeld   = down(VK_SPACE) || down('W') || down(VK_UP);

    // 边沿检测：这一帧按着、上一帧没按，才算"刚按下"。
    // 为什么不能直接用"按着"：跳跃和冲刺是"触发一次"的动作，
    // 如果按住每一帧都触发，人就会一直弹、一直冲。
    static bool lastSpace = false;
    static bool lastShift = false;
    in.jumpPressed = in.jumpHeld && !lastSpace;
    in.dashPressed = down(VK_SHIFT) && !lastShift;
    lastSpace = in.jumpHeld;
    lastShift = down(VK_SHIFT);

    if (down('Q')) quit = true;
    if (down('R')) restart = true;
    return in;
}

// =====================================================================
//  8. 整合：RunGame
//
//  这个函数是"总装车间"，把四个人写的零件装成一台机器：
//     地图（我）  + 玩家与物理（B）  + 输入采样（这里）  + 渲染（这里，C 可替换）
//
//  循环结构是标准的"固定步长 + 可变渲染"：
//     物理永远以 1/60 秒为一步，不管你的电脑跑多快；
//     渲染则每帧一次。这样低配机器上游戏是"变卡"，而不是"变慢"。
// =====================================================================
static void ScreenInit()
{
    // 打开 ANSI 转义序列支持（Win10 以后的控制台默认关着）
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(h, &mode))
        SetConsoleMode(h, mode | 0x0004 /*ENABLE_VIRTUAL_TERMINAL_PROCESSING*/);

    SetConsoleOutputCP(936);    // 本工程的中文是 GBK
    SetConsoleTitleA("终端骑士");
    system("cls");
}

static void HideCursor(bool hide)
{
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO info;
    if (GetConsoleCursorInfo(h, &info))
    {
        info.bVisible = hide ? FALSE : TRUE;
        SetConsoleCursorInfo(h, &info);
    }
}

// 一屏 HUD。放在这里而不是拆成 C 的模块，是因为它需要"本局状态"：
// 宝石数、用时、死亡次数。这些状态现在都在 RunGame 的局部变量里。
static void DrawHud(const GameMap& map, int gems, int deaths, float seconds,
                    const char* msg, bool win)
{
    char line[128];

    snprintf(line, sizeof(line), " 终端骑士  宝石 %d/%d   用时 %.1fs   失误 %d",
             gems, map.GemTotal(), seconds, deaths);
    DrawText(VIEW_H, line, C_HUD);

    DrawText(VIEW_H + 1,
             " A/D 移动   SPACE 跳   SHIFT 冲刺   R 重来   Q 退出", C_NONE);

    DrawText(VIEW_H + 2, msg, win ? C_EXIT : C_WARN);

    if (map.GemLeft() == 0)
        DrawText(VIEW_H + 3, " 宝石集齐了！去最右边的 E 出口", C_EXIT);
    else
        DrawText(VIEW_H + 3, " 先把 'o' 全部收集，出口才会打开", C_NONE);
}

// 死亡/胜利时的小停顿，避免"一帧跳过"什么都看不见
static void Pause(int ms)
{
    Sleep(ms);
}

int RunClassicGame(const std::string& levelPath)
{
    ScreenInit();
    HideCursor(true);

    string err;
    GameMap map;
    if (!map.Load(levelPath, err))
    {
        HideCursor(false);
        printf("\n[错误] 地图载入失败：\n%s\n", err.c_str());
        printf("按任意键返回菜单...\n");
        return 1;
    }

    Player player;
    player.body.x = (float)map.SpawnX();
    player.body.y = (float)map.SpawnY() - (PLAYER_H - 1.0f);   // 让脚刚好站在格子上

    int   deaths  = 0;
    float seconds = 0.0f;
    int   gems    = 0;
    char  msg[128] = "收集全部宝石，然后走到 E";

    Camera cam;
    cam.Follow(player.body.x, player.body.y);

    bool quit = false;
    bool restart = false;
    bool win = false;

    auto last = chrono::steady_clock::now();
    float acc = 0.0f;

    while (!quit && !win)
    {
        // ---- 1. 输入（每帧一次）----
        Input in = ReadInput(quit, restart);
        if (restart) break;

        // ---- 2. 物理（固定步长）----
        auto now = chrono::steady_clock::now();
        float frame = chrono::duration<float>(now - last).count();
        last = now;
        if (frame > 0.20f) frame = 0.20f;    // 切窗口回来时别一次补 10 秒
        acc += frame;

        while (acc >= STEP)
        {
            player.Update(in, map.View(), STEP);
            map.UpdateEnemies(STEP);
            seconds += STEP;

            // 吃宝石
            int got = map.CollectGems(player.body.x, player.body.y,
                                      player.body.w, player.body.h);
            if (got > 0)
            {
                gems += got;
                snprintf(msg, sizeof(msg), "吃到宝石 x%d（还剩 %d）", got, map.GemLeft());
            }

            // 撞敌人
            for (int i = 0; i < map.EnemyTotal(); ++i)
            {
                const ClassicEnemy& e = map.EnemyAt(i);
                if (!e.alive) continue;
                if (!AabbOverlap(player.body.x, player.body.y, player.body.w, player.body.h,
                                 e.x + 0.1f, e.y + 0.1f, 0.8f, 0.8f)) continue;
                if (player.Invulnerable()) continue;

                ++deaths;
                player.body.x = (float)map.SpawnX();
                player.body.y = (float)map.SpawnY() - (PLAYER_H - 1.0f);
                player.body.vx = 0.0f;
                player.body.vy = 0.0f;
                // 复活后给 1 秒无敌：否则敌人正好停在出生点上时，
                // 每一帧都会"又撞一次"，一步都走不出去（这就是自测时空转的原因）
                player.invuln = 1.0f;
                snprintf(msg, sizeof(msg), "被撞了！回到出生点（失误 %d）", deaths);
                break;
            }

            // 到出口
            if (map.AtExit(player.body.x, player.body.y, player.body.w, player.body.h))
            {
                win = true;
                acc = 0.0f;
                break;
            }

            acc -= STEP;
        }

        // ---- 3. 渲染 ----
        cam.Follow(player.body.x, player.body.y);

        ClearFb();
        DrawWorld(map, cam);

        for (int i = 0; i < map.GemTotal(); ++i)
        {
            const ClassicGem& g = map.GemAt(i);
            if (!g.taken) DrawEntity(cam, g.x, g.y, 'o', C_GEM);
        }
        for (int i = 0; i < map.EnemyTotal(); ++i)
        {
            const ClassicEnemy& e = map.EnemyAt(i);
            if (!e.alive) continue;
            DrawEntity(cam, (int)floor(e.x), (int)floor(e.y), e.kind, e.kind == 'g' ? C_ENEMY : C_FLY);
        }
        DrawEntity(cam, (int)floor(player.body.x + 0.1f),
                   (int)floor(player.body.y + 0.1f), '@', C_PLAYER);

        DrawHud(map, gems, deaths, seconds, msg, win);
        FlushFb();

        Sleep(1);   // 别把一颗 CPU 核跑满
    }

    // ---- 4. 结束画面 ----
    if (win)
    {
        for (int i = 3; i > 0; --i)
        {
            ClearFb();
            char line[128];
            snprintf(line, sizeof(line), "通关！用时 %.1fs，失误 %d 次", seconds, deaths);
            DrawText(10, "========================================", C_EXIT);
            DrawText(11, "            通  关", C_EXIT);
            DrawText(12, line, C_EXIT);
            DrawText(13, "========================================", C_EXIT);
            snprintf(line, sizeof(line), "             %d 秒后回到标题", i);
            DrawText(15, line, C_NONE);
            FlushFb();
            Pause(1000);
        }
    }

    HideCursor(false);
    system("cls");
    return 0;
}
