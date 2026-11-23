//  按键： A / D 移动    SPACE 跳    R 重来    Q 退出
//
//  地图文件格式：18 行，每行 83 个字符
//  图例：  # 墙    = 单向平台    . 空气    o 宝石
//          g 巡逻怪   f 飞行怪   @ 出生点   E 出口
// =====================================================================
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <conio.h>
#include <iostream>
#include <string>
#include <string.h>
#include <math.h>
using namespace std;
// =====================================================================
//  1. 地图数据
//     MAP_W 必须等于每行的字符数；MAP_H 必须等于行数。
//     这两个数字和下面那张表是"人工约定"，所以载入时要校验（见 loadLevel）。
// =====================================================================
static const int MAP_W = 83;
static const int MAP_H = 18;
static const int VIEW_W = 40;      // 视口宽（格）→ 80 列 ÷ 2 字符
static const int VIEW_H = 18;      // 视口高（行）→ 和地图等高，竖向不用滚
static const char* MAP[MAP_H] = {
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
// 运行时地形：实体被抽走，只剩 # = . E
static char gMap[MAP_H][MAP_W + 1];
// =====================================================================
//  2. 颜色与帧缓冲
// =====================================================================
static const int C_NONE = 0, C_WALL = 1, C_PLAT = 2, C_PLAYER = 3,
C_ENEMY = 4, C_FLY = 5, C_GEM = 6, C_EXIT = 7,
C_HUD = 8, C_WARN = 9;
static const char* COL[10] = {
    "0", "90", "37", "96", "91", "95", "93", "92", "97", "93"
};
static const int ROWS = VIEW_H + 4;      // 18 行画面 + 4 行 HUD = 22
static const int COLS = VIEW_W * 2;      // 80 列
static char          fb[ROWS][COLS];
static unsigned char fc[ROWS][COLS];
static void clearFB() {
    for (int y = 0; y < ROWS; ++y)
        for (int x = 0; x < COLS; ++x) { fb[y][x] = ' '; fc[y][x] = C_NONE; }
}//清画布
static void put(int x, int y, char ch, int color) {
    if (x < 0 || x >= COLS || y < 0 || y >= ROWS) return;   // 屏幕外安静丢弃
    fb[y][x] = ch;
    fc[y][x] = (unsigned char)color;
}
static void drawText(int row, const char* s, int color) {
    if (row < 0 || row >= ROWS) return;
    for (int i = 0; s[i] && i < COLS; ++i) put(i, row, s[i], color);
}
// 整帧拼成一个 string，最后一次性写出（不要每个字符都 cout）
static void flushFB() {
    static string out;
    out.clear();
    out.reserve(ROWS * COLS * 6);
    out += "\x1b[H";                       // 光标回左上角
    for (int y = 0; y < ROWS; ++y) {
        int cur = -1;
        for (int x = 0; x < COLS; ++x) {
            int c = fc[y][x];
            if (c != cur) {                // 颜色变化时才发转义码
                out += "\x1b[";
                out += COL[c];
                out += "m";
                cur = c;
            }
            out += fb[y][x];
        }
        out += "\x1b[0m\r\n";
    }
    cout.write(out.data(), out.size());
    cout.flush();
}
// =====================================================================
//  3. 地图查询：唯一入口
//     越界一律当墙 —— 这是玩家飞不出地图的根本保证
// =====================================================================
static char tileAt(int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= MAP_W || ty >= MAP_H) return '#';
    return gMap[ty][tx];
}
static bool solid(int tx, int ty) { return tileAt(tx, ty) == '#'; }
static bool oneWay(int tx, int ty) { return tileAt(tx, ty) == '='; }
// =====================================================================
//  4. 实体与载入
// =====================================================================
struct Gem { int x, y; bool taken; };
struct Enemy { char kind; int x, y; };      // 'g' 巡逻怪  'f' 飞行怪
struct Body { float x, y, vx, vy, w, h; bool onGround; };
static Gem   gGems[32];
static int   gGemCount = 0, gGemLeft = 0;
static Enemy gEnemies[16];
static int   gEnemyCount = 0;
static int   gSpawnX = 2, gSpawnY = 15;
static bool loadLevel() {
    gGemCount = gEnemyCount = 0;
    gSpawnX = 2; gSpawnY = 15;
    // ---- 拷贝 + 行宽校验 ----
    for (int y = 0; y < MAP_H; ++y) {
        int len = (int)strlen(MAP[y]);
        if (len != MAP_W) {
            cout << "MAP 第 " << y << " 行有 " << len
                << " 个字符，应该是 " << MAP_W << "\n";
            return false;
        }
        strncpy_s(gMap[y], MAP[y], MAP_W);
        gMap[y][MAP_W] = '\0';             // strncpy 不保证补 '\0'
    }
    // ---- 抽出实体：格子里变回 '.' ----
    int spawns = 0;
    for (int y = 0; y < MAP_H; ++y) {
        for (int x = 0; x < MAP_W; ++x) {
            char c = gMap[y][x];
            if (c == '@') {
                gSpawnX = x; gSpawnY = y; ++spawns;
                gMap[y][x] = '.';
            }
            else if (c == 'o') {
                if (gGemCount < 32) {
                    gGems[gGemCount].x = x;
                    gGems[gGemCount].y = y;
                    gGems[gGemCount].taken = false;
                    ++gGemCount;
                }
                else {
                    cout << "宝石超过上限 32，第 (" << x << "," << y << ") 颗被丢弃\n";
                }
                gMap[y][x] = '.';
            }
            else if (c == 'g' || c == 'f') {
                if (gEnemyCount < 16) {
                    gEnemies[gEnemyCount].kind = c;
                    gEnemies[gEnemyCount].x = x;
                    gEnemies[gEnemyCount].y = y;
                    ++gEnemyCount;
                }
                else {
                    cout << "敌人超过上限 16，(" << x << "," << y << ") 被丢弃\n";
                }
                gMap[y][x] = '.';
            }
            else if (c != '.' && c != '#' && c != '=' && c != 'E') {
                cout << "第 " << y + 1 << " 行第 " << x + 1
                    << " 列: 不认识的字符 '" << c << "'\n";
                return false;
            }
        }
    }
    if (spawns != 1) {
        cout << "'@' 必须有且只有一个，现在有 " << spawns << " 个\n";
        return false;
    }
    gGemLeft = gGemCount;
    return true;
}