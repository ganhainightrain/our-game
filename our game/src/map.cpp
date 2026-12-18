// 由郭嘉通在ai辅助下完成。
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS

#include <windows.h>
#pragma comment(lib, "user32.lib")

#include "map.h"
#include "game_console.h"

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
        out += y + 1 < ROWS ? "\x1b[0m\r\n" : "\x1b[0m";
    }
    DWORD written = 0;
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), out.data(), static_cast<DWORD>(out.size()), &written, nullptr);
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

    if (!path.empty()) return false;
    return LoadBuiltIn(err);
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

namespace {
class ClassicScreen {
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
public:
    bool valid = GetConsoleMode(output, &mode) != 0;
    ClassicScreen() {
        if (valid) {
            SetConsoleMode(output, (mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) & ~ENABLE_WRAP_AT_EOL_OUTPUT);
            printf("\x1b[2J\x1b[H\x1b[?25l");
            fflush(stdout);
        }
    }
    ~ClassicScreen() {
        if (valid) {
            printf("\x1b[0m\x1b[2J\x1b[H\x1b[?25h");
            fflush(stdout);
            SetConsoleMode(output, mode);
        }
    }
    bool Fits() const {
        CONSOLE_SCREEN_BUFFER_INFO info{};
        return GetConsoleScreenBufferInfo(output, &info) &&
               info.srWindow.Right - info.srWindow.Left + 1 >= COLS &&
               info.srWindow.Bottom - info.srWindow.Top + 1 >= ROWS;
    }
};
}

int RunClassicGame(const std::string& levelPath)
{
    string err;
    GameMap map;
    auto load = [&] {
        return levelPath.empty() ? map.LoadBuiltIn(err) : map.Load(levelPath, err);
    };
    if (!load() || !map.ExitCount()) {
        printf("经典关卡需要有效地图和出口 E。%s\n", err.c_str());
        return 1;
    }
    ConsoleKeyboard keys(true);
    ClassicScreen screen;
    if (!keys.Available() || !screen.valid) return 1;

    Player player;
    Input pending;
    Camera cam;
    bool won = false, god = false, freeze = false, small = false;
    int deaths = 0, speed = 2;
    double elapsed = 0, acc = 0, render = 1;
    string message;
    auto respawn = [&] {
        player.Reset(static_cast<float>(map.SpawnX()), map.SpawnY() + 1.0f - PLAYER_H);
        player.invuln = 1;
        pending = {};
    };
    auto reset = [&] {
        respawn();
        elapsed = acc = 0;
        deaths = 0;
        won = false;
        message = "收集全部 o 宝石，抵达 E 出口。碰到敌人后保留已收集的宝石。";
    };
    reset();
    auto last = chrono::steady_clock::now();
    for (;;) {
        keys.Poll();
        if (keys.Pressed('Q') || keys.Pressed(VK_ESCAPE)) break;
        const auto now = chrono::steady_clock::now();
        const double delta = min(0.2, chrono::duration<double>(now-last).count());
        last = now;
        if (!screen.Fits()) {
            if (!small) {
                printf("\x1b[2J\x1b[H请放大窗口至至少 80 列、22 行。Q 退出");
                fflush(stdout);
            }
            small = true;
            pending = {};
            Sleep(30);
            continue;
        }
        if (small) {
            small = false;
            render = 1;
            keys.SuppressHeld();
        }
        if (keys.Pressed('R')) {
            if (!load()) return 1;
            reset();
            keys.SuppressHeld();
            render = 1;
            last = chrono::steady_clock::now();
            continue;
        }
        if (!won && keys.Pressed(VK_F5)) {
            GmPanel gm;
            gm.Toggle(L"无敌", god);
            gm.Speed(speed);
            gm.Toggle(L"冻结敌人", freeze);
            gm.Action(L"回到出生点", respawn);
            gm.Action(L"收集所有宝石", [&] {
                map.CollectGems(0, 0, static_cast<float>(map.Width()), static_cast<float>(map.Height()));
                message = "已集齐宝石，前往 E 出口。";
            });
            gm.Show(keys);
            pending = {};
            acc = 0;
            render = 1;
            last = chrono::steady_clock::now();
            continue;
        }
        if (!won) {
            pending.left = keys.Held('A') || keys.Held(VK_LEFT);
            pending.right = keys.Held('D') || keys.Held(VK_RIGHT);
            pending.jumpHeld = keys.Held(VK_SPACE) || keys.Held('W') || keys.Held(VK_UP);
            pending.jumpPressed |= keys.Pressed(VK_SPACE) || keys.Pressed('W') || keys.Pressed(VK_UP);
            pending.dashPressed |= keys.Pressed(VK_SHIFT) || keys.Pressed('K');
            acc += delta * speed / 2.0;
            elapsed += delta;
        }
        while (!won && acc >= STEP) {
            acc -= STEP;
            player.DebugGod(god);
            player.Update(pending, map.View(), STEP);
            pending.jumpPressed = pending.dashPressed = false;
            if (!freeze) map.UpdateEnemies(STEP);
            const Body& b = player.body;
            if (map.CollectGems(b.x, b.y, b.w, b.h))
                message = "收集到宝石！还剩 " + to_string(map.GemLeft()) + " 颗";
            for (int i = 0; i < map.EnemyTotal(); ++i) {
                const auto& e = map.EnemyAt(i);
                if (!e.alive || player.Invulnerable()) continue;
                if (!AabbOverlap(b.x, b.y, b.w, b.h, e.x+0.1f, e.y+0.1f, 0.8f, 0.8f)) continue;
                ++deaths;
                respawn();
                message = "碰到敌人，已回到出生点。起跳后再按一次跳跃可二段跳。";
                break;
            }
            won = map.AtExit(b.x, b.y, b.w, b.h);
        }
        render += delta;
        if (render < 1.0/30.0) { Sleep(2); continue; }
        render = 0;
        cam.Follow(player.body.x, player.body.y);
        ClearFb();
        DrawWorld(map, cam);
        for (int i = 0; i < map.GemTotal(); ++i) {
            const auto& gem = map.GemAt(i);
            if (!gem.taken) DrawEntity(cam, gem.x, gem.y, 'o', C_GEM);
        }
        for (int i = 0; i < map.EnemyTotal(); ++i) {
            const auto& e = map.EnemyAt(i);
            if (e.alive) DrawEntity(cam, static_cast<int>(floor(e.x)), static_cast<int>(floor(e.y)),
                                    e.kind, e.kind == 'g' ? C_ENEMY : C_FLY);
        }
        const Body& b = player.body;
        const int px = static_cast<int>(floor(b.x + b.w/2));
        const int feet = static_cast<int>(floor(b.y + b.h - 0.01f));
        DrawEntity(cam, px, feet-1, '@', player.Invulnerable() ? C_GEM : C_PLAYER);
        DrawEntity(cam, px, feet, player.Dashing() ? '>' : '|', C_PLAYER);
        char status[160];
        snprintf(status, sizeof(status), " 经典模式   宝石 %d/%d   用时 %.1fs   失误 %d   %s %s",
                 map.GemTotal()-map.GemLeft(), map.GemTotal(), elapsed, deaths,
                 god ? "无敌" : "", freeze ? "敌人冻结" : "");
        DrawText(VIEW_H, status, C_HUD);
        DrawText(VIEW_H+1, " A/D 移动   空格 二段跳   K/Shift 冲刺   F5 GM   R 重开   Q 退出", C_HUD);
        DrawText(VIEW_H+2, won ? " 通关！按 R 再玩一次，或按 Q 返回菜单。" : message.c_str(), won ? C_EXIT : C_WARN);
        if (!won) DrawText(VIEW_H+3, map.GemLeft() ? " 找齐 o 才能打开 E 出口，冲刺可以穿过敌人。" :
                           " 出口已开启，前往 E！", map.GemLeft() ? C_GEM : C_EXIT);
        FlushFb();
    }
    return 0;
}
