// 由郭嘉通在ai辅助下完成。
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS

#include <windows.h>
#pragma comment(lib, "user32.lib")

#include "map.h"

#include "player.h"
#include "tuning.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace std;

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

enum {
    C_NONE = 0, C_WALL, C_PLAT, C_PLAYER, C_ENEMY,
    C_FLY, C_GEM, C_EXIT, C_HUD, C_WARN
};

static const char* COL[10] = {
    "0", "90", "37", "96", "91", "95", "93", "92", "97", "93"
};

static const int HUD_ROWS = 4;
static const int ROWS = VIEW_H + HUD_ROWS;
static const int COLS = VIEW_W * 2;

// 每个格子存一个完整的 UTF-8 字符；汉字占两列，第二列留空由 FlushFb 跳过。
static string        gFb[ROWS][COLS];
static unsigned char gFc[ROWS][COLS];

static void ClearFb()
{
    for (int y = 0; y < ROWS; ++y)
        for (int x = 0; x < COLS; ++x) { gFb[y][x] = " "; gFc[y][x] = C_NONE; }
}

static void Put(int x, int y, char ch, int color)
{
    if (x < 0 || x >= COLS || y < 0 || y >= ROWS) return;
    gFb[y][x].assign(1, ch);
    gFc[y][x] = (unsigned char)color;
}

// 终端里 CJK 字符占两列；返回一个 UTF-8 字符的显示宽度。
static int GlyphWidth(const string& glyph)
{
    const unsigned char c = static_cast<unsigned char>(glyph[0]);
    unsigned cp = c;
    if ((c & 0xE0) == 0xC0 && glyph.size() >= 2)
        cp = ((c & 0x1Fu) << 6) |
             (static_cast<unsigned char>(glyph[1]) & 0x3Fu);
    else if ((c & 0xF0) == 0xE0 && glyph.size() >= 3)
        cp = ((c & 0x0Fu) << 12) |
             ((static_cast<unsigned char>(glyph[1]) & 0x3Fu) << 6) |
             (static_cast<unsigned char>(glyph[2]) & 0x3Fu);
    else if ((c & 0xF8) == 0xF0 && glyph.size() >= 4)
        cp = ((c & 0x07u) << 18) |
             ((static_cast<unsigned char>(glyph[1]) & 0x3Fu) << 12) |
             ((static_cast<unsigned char>(glyph[2]) & 0x3Fu) << 6) |
             (static_cast<unsigned char>(glyph[3]) & 0x3Fu);

    if (cp >= 0x1100 && (cp <= 0x115F || cp == 0x2329 || cp == 0x232A ||
        (cp >= 0x2E80 && cp <= 0xA4CF && cp != 0x303F) ||
        (cp >= 0xAC00 && cp <= 0xD7A3) || (cp >= 0xF900 && cp <= 0xFAFF) ||
        (cp >= 0xFE30 && cp <= 0xFE4F) || (cp >= 0xFF00 && cp <= 0xFF60) ||
        (cp >= 0xFFE0 && cp <= 0xFFE6))) return 2;
    return 1;
}

static void DrawText(int row, const char* s, int color)
{
    if (row < 0 || row >= ROWS) return;
    int col = 0;
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(s);
         *p && col < COLS;)
    {
        int len = 1;
        if ((p[0] & 0xE0) == 0xC0) len = 2;
        else if ((p[0] & 0xF0) == 0xE0) len = 3;
        else if ((p[0] & 0xF8) == 0xF0) len = 4;

        string glyph;
        for (int k = 0; k < len && p[k] != 0; ++k)
            glyph.push_back(static_cast<char>(p[k]));
        const int width = GlyphWidth(glyph);
        if (col + width > COLS) break;

        gFb[row][col] = glyph;
        gFc[row][col] = (unsigned char)color;
        if (width == 2)
        {
            gFb[row][col + 1].clear();
            gFc[row][col + 1] = (unsigned char)color;
        }
        col += width;
        p += glyph.size();
    }
}

static void FlushFb()
{
    static string out;
    out.clear();
    out.reserve(ROWS * COLS * 8);
    out += "\x1b[H";

    for (int y = 0; y < ROWS; ++y)
    {
        int cur = -1;
        for (int x = 0; x < COLS; ++x)
        {
            if (gFb[y][x].empty()) continue;
            int c = gFc[y][x];
            if (c != cur)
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

GameMap::GameMap()
{
    for (int y = 0; y < MAP_H; ++y)
        for (int x = 0; x < MAP_W; ++x)
            grid_[y][x] = '.';
    for (int y = 0; y < MAP_H; ++y) grid_[y][MAP_W] = '\0';
}

bool GameMap::FillFromLines(const vector<string>& lines, string& err)
{
    LevelChecker checker(MAP_W, MAP_H);
    vector<LevelError> errs;
    checker.Check(lines, errs);
    if (CountFatal(errs) > 0)
    {
        err = FormatErrors(errs);
        return false;
    }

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
                grid_[y][x] = '.';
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
                e.dir = (x % 2 == 0) ? 1 : -1;
                enemies_.push_back(e);
                grid_[y][x] = '.';
            }
            else if (c == 'E')
            {
                ++exitCount_;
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
    view_.rows = rowPtrs_.data();
}

bool GameMap::Load(const string& path, string& err)
{
    if (!path.empty())
    {
        LevelLoader loader(MAP_W, MAP_H);
        LevelData lv;
        vector<LevelError> errs;
        if (loader.Load(path, lv, errs) && lv.Usable())
        {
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

        err = "地图文件有问题：" + FormatErrors(errs);
    }
    else
    {
        err = "没有指定地图文件";
    }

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

void GameMap::UpdateEnemies(float dt, float gravitySpeed)
{
    (void)gravitySpeed;
    for (size_t i = 0; i < enemies_.size(); ++i)
    {
        ClassicEnemy& e = enemies_[i];
        e.t += dt;

        if (e.kind == 'g')
        {
            float nx = (float)e.x + e.dir * 3.0f * dt;
            int probeX = (e.dir > 0) ? (int)floor(nx + 0.99f) : (int)floor(nx);
            bool blocked = IsSolid(probeX, (int)floor(e.y));
            bool cliff = !IsSolid(probeX, (int)floor(e.y) + 1) && !IsOneWay(probeX, (int)floor(e.y) + 1);
            if (blocked || cliff) { e.dir = -e.dir; continue; }
            e.x = nx;
        }
        else
        {
            float nx = (float)e.x + e.dir * 2.5f * dt;
            int probeX = (e.dir > 0) ? (int)floor(nx + 0.99f) : (int)floor(nx);
            if (IsSolid(probeX, (int)floor(e.y))) { e.dir = -e.dir; }
            else { e.x = nx; }

            e.y = e.baseY + sinf(e.t * 2.0f) * 1.5f;
        }
    }
}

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

struct Camera {
    int left = 0;
    int top  = 0;

    void Follow(float px, float py)
    {
        int x = (int)floor(px) - VIEW_W / 2;
        int y = (int)floor(py) - VIEW_H / 2;
        if (x < 0) x = 0;
        if (x > MAP_W - VIEW_W) x = MAP_W - VIEW_W;
        if (y < 0) y = 0;
        if (y > MAP_H - VIEW_H) y = MAP_H - VIEW_H;
        left = x;
        top  = y;
    }
};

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
            Put(sx * 2, sy, ch, color);
            Put(sx * 2 + 1, sy, ch, color);
        }
    }
}

static void DrawEntity(const Camera& cam, int tx, int ty, char ch, int color)
{
    int sx = tx - cam.left;
    int sy = ty - cam.top;
    if (sx < 0 || sx >= VIEW_W || sy < 0 || sy >= VIEW_H) return;
    Put(sx * 2, sy, ch, color);
    Put(sx * 2 + 1, sy, ch, color);
}

static Input ReadInput(bool& quit, bool& restart)
{
    Input in{};

    auto down = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };

    in.left       = down('A') || down(VK_LEFT);
    in.right      = down('D') || down(VK_RIGHT);
    in.jumpHeld   = down(VK_SPACE) || down('W') || down(VK_UP);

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

class ClassicInputMode
{
public:
    ClassicInputMode() : handle_(GetStdHandle(STD_INPUT_HANDLE))
    {
        DWORD mode = 0;
        if (GetConsoleMode(handle_, &mode))
        {
            savedMode_ = mode;
            if (SetConsoleMode(handle_, mode & ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT)))
                active_ = true;
        }
        FlushConsoleInputBuffer(handle_);
    }

    void DiscardPending() const { FlushConsoleInputBuffer(handle_); }

    ~ClassicInputMode()
    {
        if (active_) SetConsoleMode(handle_, savedMode_);
        FlushConsoleInputBuffer(handle_);
    }

private:
    HANDLE handle_;
    DWORD  savedMode_ = 0;
    bool   active_ = false;
};

static void ScreenInit()
{
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(h, &mode))
        SetConsoleMode(h, mode | 0x0004                                       );

    SetConsoleOutputCP(CP_UTF8);
    SetConsoleTitleW(L"终端骑士");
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

static void Pause(int ms)
{
    Sleep(ms);
}

int RunClassicGame(const std::string& levelPath)
{
    ClassicInputMode inputMode;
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
    player.body.y = (float)map.SpawnY() - (PLAYER_H - 1.0f);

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
        inputMode.DiscardPending();
        Input in = ReadInput(quit, restart);
        if (restart) break;

        auto now = chrono::steady_clock::now();
        float frame = chrono::duration<float>(now - last).count();
        last = now;
        if (frame > 0.20f) frame = 0.20f;
        acc += frame;

        while (acc >= STEP)
        {
            player.Update(in, map.View(), STEP);
            map.UpdateEnemies(STEP);
            seconds += STEP;

            int got = map.CollectGems(player.body.x, player.body.y,
                                      player.body.w, player.body.h);
            if (got > 0)
            {
                gems += got;
                snprintf(msg, sizeof(msg), "吃到宝石 x%d（还剩 %d）", got, map.GemLeft());
            }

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
                player.invuln = 1.0f;
                snprintf(msg, sizeof(msg), "被撞了！回到出生点（失误 %d）", deaths);
                break;
            }

            if (map.AtExit(player.body.x, player.body.y, player.body.w, player.body.h))
            {
                win = true;
                acc = 0.0f;
                break;
            }

            acc -= STEP;
        }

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

        Sleep(1);
    }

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
