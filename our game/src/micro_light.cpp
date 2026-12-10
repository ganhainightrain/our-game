//  按键： A / D 移动    SPACE 跳    R 重来    Q 退出
//
//  地图文件格式：18 行，每行 108 个字符
//  图例：  # 墙    = 单向平台    . 空气    o 宝石
//          g 巡逻怪   f 飞行怪   @ 出生点   E 出口
// =====================================================================
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <chrono>
#include <iostream>
#include <string>
#include <string.h>
#include <math.h>
#include <algorithm>
#include <array>
#include <memory>
#include <cstdio>
#include <cwchar>
#include <span>
#include <string_view>
#include "skills.h"
#include "game_debug.h"
#include "level.h"
#include "micro_light.h"
using namespace std;
// =====================================================================
//  1. 地图数据
//     MAP_W 必须等于每行的字符数；MAP_H 必须等于行数。
//     这两个数字和下面那张表是"人工约定"，所以载入时要校验（见 loadLevel）。
// =====================================================================
static const int MAP_W = 108;
static const int MAP_H = 18;
static const char* MAP[MAP_H] = {
    "############################################################################################################",
    "#..........................................................................................................#",
    "#..........................................................................................................#",
    "#..........................................................................................................#",
    "#..........................................................................................................#",
    "#..........................................................................................................#",
    "#..........................................................................................................#",
    "#..........................................................................................................#",
    "#........................................................f.........................f.......................#",
    "#.......................o.......o..............................======......................................#",
    "#.....................=====...=====.......................o.........................................o......#",
    "#.................o......................o..............======..................=====...........======.....#",
    "#...............=====....f............======........s.....................os..............o..s.............#",
    "#...........o...................................=======.................=======.........=======............#",
    "#.........=====.............................#.....................#........................................#",
    "#...@.........g..............s...#.....c....#...g............b....#..c........g......#.....b.....#...c...E.#",
    "############################################################################################################",
    "############################################################################################################",

};
// 运行时地形：实体被抽走，只剩 # = . E
static char gMap[MAP_H][MAP_W + 1];
static int gMapWidth = MAP_W;
// =====================================================================
//  2. 颜色与帧缓冲
// =====================================================================
enum Color : unsigned char {
    C_NONE, C_WALL, C_PLAT, C_PLAYER, C_ENEMY, C_FLY, C_GEM, C_EXIT,
    C_HUD, C_WARN, C_TRAIL, C_BOLT, C_SLASH, C_PULSE, C_BACK, C_FLASH,
    C_DEPTH, C_RIB, C_WINDOW, C_EDGE, C_STEEL,
    C_PANEL, C_HEADER, C_MUTED, C_METER, C_HEALTH,
    C_HOOD, C_VISOR, C_ARMOR, C_CAPE, C_SCARF, C_BOOT,
    C_HERO_DASH, C_HERO_HURT, C_HERO_DOWN, C_SIGNAL,
    C_DRONE_SHELL, C_DRONE_LENS, C_DRONE_DUCT, C_DRONE_SHIELD, C_DRONE_JET, C_COUNT
};
static constexpr const wchar_t* COL[] = {
    L"38;5;244;48;5;233", L"38;5;60;48;5;235", L"38;5;74;48;5;236",
    L"38;5;123;48;5;233", L"38;5;210;48;5;233", L"38;5;183;48;5;233",
    L"38;5;221;48;5;233", L"38;5;121;48;5;23", L"38;5;252;48;5;234",
    L"38;5;215;48;5;233", L"38;5;37;48;5;233", L"38;5;87;48;5;233",
    L"38;5;229;48;5;233", L"38;5;177;48;5;233", L"38;5;239;48;5;233",
    L"38;5;231;48;5;233",
    L"38;5;236;48;5;234", L"38;5;237;48;5;235", L"38;5;65;48;5;235",
    L"38;5;73;48;5;237", L"38;5;60;48;5;236",
    L"38;5;67;48;5;234", L"38;5;159;48;5;236", L"38;5;109;48;5;234",
    L"38;5;242;48;5;234", L"38;5;120;48;5;234",
    L"38;5;231;48;5;24", L"38;5;232;48;5;123", L"38;5;159;48;5;30",
    L"38;5;67;48;5;17", L"38;5;230;48;5;167", L"38;5;146;48;5;60",
    L"38;5;231;48;5;37", L"38;5;231;48;5;160", L"38;5;217;48;5;238",
    L"38;5;233;48;5;221",
    L"38;5;251;48;5;60", L"38;5;232;48;5;215", L"38;5;222;48;5;95",
    L"38;5;153;48;5;24", L"38;5;232;48;5;177"
};
static_assert(std::size(COL) == C_COUNT);
constexpr int MIN_COLS = 80, MIN_ROWS = 23, MAX_COLS = 132, MAX_ROWS = 42, HUD_ROWS = 5;
static int columns = MIN_COLS, lines = MIN_ROWS;
static wchar_t       fb[MAX_ROWS][MAX_COLS];
static unsigned char fc[MAX_ROWS][MAX_COLS];
static int hudStart() { return lines - HUD_ROWS; }
static void clearFB() {
    for (int y = 0; y < lines; ++y)
        for (int x = 0; x < columns; ++x) {
            fb[y][x] = L' ';
            fc[y][x] = y >= hudStart() ? C_PANEL : C_NONE;
        }
}
// The interface uses ASCII and Han characters. Each Han character claims two cells.
static int glyphWidth(wchar_t ch) { return ch >= L'\u3400' && ch <= L'\u9fff' ? 2 : 1; }
static void clearGlyphAt(int x, int y) {
    if (fb[y][x] == 0 && x > 0) fb[y][x - 1] = L' ';
    else if (x + 1 < columns && fb[y][x + 1] == 0) fb[y][x + 1] = L' ';
    fb[y][x] = L' ';
}
static void put(int x, int y, wchar_t ch, int color) {
    const int width = glyphWidth(ch);
    if (x < 0 || x + width > columns || y < 0 || y >= lines) return;
    clearGlyphAt(x, y);
    if (width == 2) {
        clearGlyphAt(x + 1, y);
        fb[y][x + 1] = 0;
        fc[y][x + 1] = static_cast<unsigned char>(color);
    }
    fb[y][x] = ch;
    fc[y][x] = (unsigned char)color;
}
static void drawText(int row, const wchar_t* s, Color color, int col = 0) {
    for (; *s && col < columns; ++s) {
        put(col, row, *s, color);
        col += glyphWidth(*s);
    }
}
static void flushFB(HANDLE output, bool console) {
    static std::wstring out;
    out.clear();
    out.reserve(lines * columns * 8);
    out += L"\x1b[H";
    for (int y = 0; y < lines; ++y) {
        int cur = -1;
        for (int x = 0; x < columns; ++x) {
            if (!fb[y][x]) continue;
            const int c = fc[y][x];
            if (c != cur) {
                out += L"\x1b[0;";
                out += COL[c];
                out += L'm';
                cur = c;
            }
            out += fb[y][x];
        }
        out += y + 1 < lines ? L"\x1b[0m\r\n" : L"\x1b[0m";
    }
    if (console) {
        DWORD written = 0;
        if (WriteConsoleW(output, out.data(), static_cast<DWORD>(out.size()), &written, nullptr))
            return;
    }
    // Redirected frame captures use UTF-8 regardless of the console code page.
    static std::string utf8;
    const int length = WideCharToMultiByte(CP_UTF8, 0, out.data(), static_cast<int>(out.size()),
                                           nullptr, 0, nullptr, nullptr);
    utf8.resize(length);
    WideCharToMultiByte(CP_UTF8, 0, out.data(), static_cast<int>(out.size()),
                        utf8.data(), length, nullptr, nullptr);
    DWORD written = 0;
    WriteFile(output, utf8.data(), static_cast<DWORD>(utf8.size()), &written, nullptr);
}
// =====================================================================
//  3. 地图查询：唯一入口
//     越界一律当墙 —— 这是玩家飞不出地图的根本保证
// =====================================================================
static char tileAt(int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= gMapWidth || ty >= MAP_H) return '#';
    return gMap[ty][tx];
}


// =====================================================================
//  4. 实体与载入
// =====================================================================
struct Gem { int x, y; bool taken; };
struct EnemySpawn { char kind; int x, y; };      // 'g' 巡逻怪  'f' 飞行怪

static Gem   gGems[32];
static int   gGemCount = 0, gGemLeft = 0;
static EnemySpawn gEnemies[MAX_ENEMIES];
static int   gEnemyCount = 0;
static int   gSpawnX = 2, gSpawnY = 15;
static bool loadLevel(const LevelData* editedLevel) {
    gGemCount = gEnemyCount = 0;
    gSpawnX = 2; gSpawnY = 15;
    gMapWidth = editedLevel ? editedLevel->w : MAP_W;
    if (editedLevel) {
        static_assert(LEVEL_W <= MAP_W && LEVEL_H == MAP_H);
        static_assert(LEVEL_MAX_GEMS <= std::size(gGems) && LEVEL_MAX_ENEMIES <= MAX_ENEMIES);
        for (int y = 0; y < MAP_H; ++y)
            std::copy_n(editedLevel->rows[y].c_str(), editedLevel->w + 1, gMap[y]);
        gSpawnX = editedLevel->spawnX;
        gSpawnY = editedLevel->spawnY;
        for (const auto& gem : editedLevel->gems) gGems[gGemCount++] = {gem.x, gem.y, false};
        for (const auto& enemy : editedLevel->enemies)
            gEnemies[gEnemyCount++] = {enemy.kind, enemy.x, enemy.y};
        gGemLeft = gGemCount;
        return true;
    }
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
            else if (c == 'g' || c == 'f' || c == 's' || c == 'c' || c == 'b') {
                if (gEnemyCount < MAX_ENEMIES) {
                    gEnemies[gEnemyCount].kind = c;
                    gEnemies[gEnemyCount].x = x;
                    gEnemies[gEnemyCount].y = y;
                    ++gEnemyCount;
                }
                else {
                    cout << "敌人超过上限，(" << x << "," << y << ") 被丢弃\n";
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

// B integration demo: reuses the existing map, framebuffer and debug API.
namespace {
struct ConsoleSession {
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD oldMode = 0;
    bool valid = GetConsoleMode(output, &oldMode) != 0;
    bool tooSmall = false;
    ConsoleSession() {
        if (valid) SetConsoleMode(output, (oldMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) &
                                         ~ENABLE_WRAP_AT_EOL_OUTPUT);
        std::cout << "\x1b[2J\x1b[H\x1b[?25l\x1b[?7l" << std::flush;
    }
    ~ConsoleSession() {
        std::cout << "\x1b[0m\x1b[?7h\x1b[?25h" << std::flush;
        if (valid) SetConsoleMode(output, oldMode);
    }
    bool Fit(bool overview, bool& cameraChanged) {
        CONSOLE_SCREEN_BUFFER_INFO info{};
        if (!valid || !GetConsoleScreenBufferInfo(output, &info)) return true;
        const int width = info.srWindow.Right - info.srWindow.Left + 1;
        const int height = info.srWindow.Bottom - info.srWindow.Top + 1;
        if (width < MIN_COLS || height < MIN_ROWS) {
            if (!tooSmall) {
                const wchar_t message[] = L"\x1b[2J\x1b[H请把窗口调至至少 80 列、23 行。";
                DWORD written = 0;
                WriteConsoleW(output, message, static_cast<DWORD>(std::size(message) - 1), &written, nullptr);
            }
            tooSmall = true;
            return false;
        }
        const int newColumns = std::min(width, MAX_COLS);
        const int newLines = std::min(height, overview ? MAP_H + HUD_ROWS + 1 : MAX_ROWS);
        if (tooSmall || newColumns != columns || newLines != lines) {
            columns = newColumns;
            lines = newLines;
            cameraChanged = true;
            std::cout << "\x1b[2J\x1b[H" << std::flush;
        }
        tooSmall = false;
        return true;
    }
};
class ConsoleKeyboard {
public:
    explicit ConsoleKeyboard(bool enabled) {
        if (!enabled) return;
        input = GetStdHandle(STD_INPUT_HANDLE);
        if (!GetConsoleMode(input, &oldMode)) {
            // A debugger or a launcher may redirect stdin while a console is still attached.
            input = CreateFileW(L"CONIN$", GENERIC_READ | GENERIC_WRITE,
                                FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                OPEN_EXISTING, 0, nullptr);
            if (input == INVALID_HANDLE_VALUE) return;
            ownsHandle = true;
            if (!GetConsoleMode(input, &oldMode)) return;
        }
        available = true;
        // Quick Edit can pause a classic console while its text is being selected.
        changedMode = SetConsoleMode(input, (oldMode | ENABLE_EXTENDED_FLAGS | ENABLE_WINDOW_INPUT) &
            ~(ENABLE_QUICK_EDIT_MODE | ENABLE_VIRTUAL_TERMINAL_INPUT)) != 0;
    }
    ~ConsoleKeyboard() {
        if (changedMode) SetConsoleMode(input, oldMode);
        if (ownsHandle) CloseHandle(input);
    }
    ConsoleKeyboard(const ConsoleKeyboard&) = delete;
    ConsoleKeyboard& operator=(const ConsoleKeyboard&) = delete;

    bool Available() const { return available; }
    bool Held(int key) const { return held[key]; }
    bool Pressed(int key) const { return pressed[key]; }

    void Poll() {
        pressed.fill(false);
        if (!available) return;
        DWORD waiting = 0;
        if (!GetNumberOfConsoleInputEvents(input, &waiting) || waiting == 0) return;
        INPUT_RECORD events[64];
        DWORD received = 0;
        const DWORD capacity = static_cast<DWORD>(std::size(events));
        if (!ReadConsoleInputW(input, events, std::min(waiting, capacity), &received)) return;
        for (DWORD i = 0; i < received; ++i) {
            const auto& event = events[i];
            if (event.EventType == FOCUS_EVENT && !event.Event.FocusEvent.bSetFocus) {
                held.fill(false);
                pressed.fill(false);
            }
            if (event.EventType != KEY_EVENT) continue;
            const auto& key = event.Event.KeyEvent;
            const auto code = key.wVirtualKeyCode;
            if (code == 0 || code >= held.size()) continue;
            if (key.bKeyDown && !held[code]) pressed[code] = true;
            held[code] = key.bKeyDown != FALSE;
        }
    }
private:
    HANDLE input = INVALID_HANDLE_VALUE;
    DWORD oldMode = 0;
    bool available = false, ownsHandle = false, changedMode = false;
    std::array<bool, 256> held{}, pressed{};
};

struct Viewport {
    int tileWidth, tileHeight, left, top;
    int X(float x) const { return static_cast<int>(std::floor(x * tileWidth)) - left; }
    int Y(float y) const { return 1 + static_cast<int>(std::floor(y * tileHeight)) - top; }
    void Cell(int x, int y, wchar_t glyph, Color color) const {
        if (y > 0 && y < hudStart()) put(x, y, glyph, color);
    }
    void Point(float x, float y, wchar_t glyph, Color color) const {
        Cell(X(x), Y(y), glyph, color);
    }
};

void DrawTerrain(const Viewport& view) {
    const int sx = view.tileWidth, sy = view.tileHeight;
    const int right = std::min(gMapWidth, (view.left + columns + sx - 1) / sx);
    const int bottom = std::min(MAP_H, (view.top + hudStart() - 1 + sy - 1) / sy);
    for (int y = view.top / sy; y < bottom; ++y) {
        for (int x = view.left / sx; x < right; ++x) {
            const char tile = tileAt(x, y);
            const int col = x * sx - view.left;
            const int row = 1 + y * sy - view.top;
            if (tile == '#') {
                const bool top = tileAt(x, y - 1) != '#';
                const bool start = x % 5 == 0 || tileAt(x - 1, y) != '#';
                for (int i = 0; i < sy; ++i)
                    for (int j = 0; j < sx; ++j) {
                        const bool lip = top && i == 0;
                        const wchar_t glyph = lip ? (start && j == 0 ? L'+' : L'=') :
                            start && j == 0 ? L'|' : (x % 7 == 3 && j == sx / 2 ? L':' : L' ');
                        view.Cell(col + j, row + i, glyph, lip ? C_EDGE : C_STEEL);
                    }
            } else if (tile == '=') {
                for (int j = 0; j < sx; ++j) {
                    const bool start = j == 0 && tileAt(x - 1, y) != '=';
                    const bool end = j == sx - 1 && tileAt(x + 1, y) != '=';
                    view.Cell(col + j, row, start ? L'[' : end ? L']' : L'-', C_PLAT);
                    if (sy > 1) view.Cell(col + j, row + 1, start || end ? L'|' : L' ', C_STEEL);
                }
            } else if (tile == 'E') {
                for (int i = 0; i < sy; ++i)
                    for (int j = 0; j < sx; ++j)
                        view.Cell(col + j, row + i, j == 0 ? L'[' : j == sx - 1 ? L']' : L' ', C_EXIT);
                view.Cell(col, row - 1, L'\\', C_EXIT);
                view.Cell(col + sx - 1, row - 1, L'/', C_EXIT);
            } else {
                const int bay = x / 7, panel = x % 7;
                const bool tower = y >= 5 + (bay * 11 % 8) && panel < 6;
                if (tower) {
                    const bool window = (panel == 2 || panel == 4) && (y + bay) % 4 == 0;
                    for (int i = 0; i < sy; ++i)
                        for (int j = 0; j < sx; ++j)
                            view.Cell(col + j, row + i, panel == 0 && j == 0 ? L'|' : L' ',
                                      panel == 0 && j == 0 ? C_RIB : C_DEPTH);
                    if (window) view.Cell(col + sx / 2, row, L'.', C_WINDOW);
                } else if ((x * 17 + y * 31) % 43 == 0)
                    view.Cell(col + sx / 2, row, L'.', C_BACK);
            }
        }
    }
}

struct Particle {
    float x = 0, y = 0, vx = 0, vy = 0, life = 0;
    char glyph = ' ';
    Color color = C_NONE;
};
class Effects {
public:
    void Add(float x, float y, float vx, float vy, float life, char glyph, Color color) {
        particles[next] = {x, y, vx, vy, life, glyph, color};
        next = (next + 1) % particles.size();
    }
    void Burst(float x, float y, Color color, int amount, char glyph) {
        for (int i = 0; i < amount; ++i) {
            const float angle = phase + 6.2831853f * i / amount;
            const float speed = 3.0f + (i % 4);
            Add(x, y, std::cos(angle) * speed, std::sin(angle) * speed, 0.16f + 0.03f * (i % 5),
                glyph, color);
        }
        phase += 0.74f;
    }
    void Hit(const Combat::Feedback& feed) {
        using Combat::ImpactKind;
        for (int i = 0; i < feed.impactCount; ++i) {
            const auto& hit = feed.impacts[i];
            const Color color = hit.kind == ImpactKind::Pulse ? C_PULSE :
                hit.kind == ImpactKind::Bolt ? C_BOLT :
                hit.kind == ImpactKind::Slash ? C_SLASH : C_WARN;
            Burst(hit.x, hit.y, color, hit.killed ? 11 : 5, hit.killed ? '+' : '.');
            if (hit.damage > 0)
                Add(hit.x, hit.y - 0.6f, 0, -2.3f, 0.42f, static_cast<char>('0' + hit.damage), C_FLASH);
            if (hit.kind == ImpactKind::Block)
                Add(hit.x, hit.y - 0.5f, 0, -1.9f, 0.30f, ']', C_WARN);
        }
    }
    void Update(float dt) {
        for (auto& p : particles) {
            if (p.life <= 0) continue;
            p.x += p.vx * dt; p.y += p.vy * dt; p.life -= dt;
        }
    }
    void Draw(const Viewport& view) const {
        for (const auto& p : particles) {
            if (p.life > 0) view.Point(p.x, p.y, p.glyph, p.color);
        }
    }
private:
    std::array<Particle, 160> particles{};
    std::size_t next = 0;
    float phase = 0;
};

struct SpriteBounds {
    int left, top, width, height;
};
SpriteBounds BoundsFor(const Viewport& view, const Body& body) {
    // The same world dimensions drive every sprite at both zoom levels.
    const int width = std::max(1, static_cast<int>(std::ceil(body.w * view.tileWidth)));
    const int height = std::max(1, static_cast<int>(std::round(body.h * view.tileHeight)));
    const float center = (body.x + body.w / 2) * view.tileWidth;
    const int left = static_cast<int>(std::round(center - width * 0.5f)) - view.left;
    const int bottom = view.Y(body.y + body.h - 0.001f);
    return {left, bottom - height + 1, width, height};
}

struct SpritePixel {
    wchar_t glyph;
    Color color;
};
SpritePixel SpriteInk(char pixel, int facing) {
    const wchar_t arrow = facing > 0 ? L'>' : L'<';
    switch (pixel) {
    case 'H': return {L' ', C_HOOD};
    case 'V': return {arrow, C_VISOR};
    case 'S': return {L' ', C_SCARF};
    case 'B': return {L' ', C_ARMOR};
    case 'L': return {L' ', C_BOOT};
    case 'G': return {L'+', C_SIGNAL};
    case 'M': return {L' ', C_DRONE_SHELL};
    case 'E': return {L'.', C_DRONE_LENS};
    case 'T': return {L'=', C_BOOT};
    case 'W': return {L'/', C_DRONE_SHELL};
    case 'w': return {L'\\', C_DRONE_SHELL};
    case 'O': return {L'o', C_DRONE_JET};
    case 'P': return {arrow, C_DRONE_DUCT};
    case 'R': return {L'^', C_DRONE_DUCT};
    case 'D': return {facing > 0 ? L']' : L'[', C_DRONE_SHIELD};
    case 'X': return {L'x', C_HERO_DOWN};
    default:  return {L' ', C_NONE};
    }
}
void PaintSprite(const Viewport& view, const SpriteBounds& box,
                 std::span<const std::string_view> pixels, int direction, Color flash = C_NONE) {
    const int rows = static_cast<int>(pixels.size());
    const int cols = static_cast<int>(pixels.front().size());
    for (int y = 0; y < box.height; ++y) {
        const auto source = pixels[(2 * y + 1) * rows / (2 * box.height)];
        for (int x = 0; x < box.width; ++x) {
            const char pixel = source[(2 * x + 1) * cols / (2 * box.width)];
            if (pixel == ' ') continue;
            SpritePixel ink = SpriteInk(pixel, direction);
            if (flash != C_NONE && (pixel == 'H' || pixel == 'B' || pixel == 'M' || pixel == 'E'))
                ink.color = flash;
            const int col = direction > 0 ? box.left + x : box.left + box.width - 1 - x;
            view.Cell(col, box.top + y, ink.glyph, ink.color);
        }
    }
}

void DrawRunner(const Player& player, const Viewport& view, int frame, bool damageFlash) {
    using Pose = std::array<std::string_view, 4>;
    static constexpr Pose idle{" HH", " HV", "SBG", "L L"};
    static constexpr Pose stepA{" HH", " HV", "SBG", " LL"};
    static constexpr Pose stepB{" HH", "SHV", " BG", "LL "};
    static constexpr Pose rise{" HH", " HV", "SBG", " L "};
    static constexpr Pose fall{" HH", "SHV", " BG", "L L"};
    static constexpr Pose dash{" HH", "SHV", "SBG", "L  "};
    static constexpr Pose strike{" HH", " HV", "SGB", "L L"};
    static constexpr Pose hurt{"HH ", "HV ", "SBG", " L "};
    static constexpr Pose down{"   ", "   ", "   ", "XLL"};
    const Pose* pose = &idle;
    switch (player.state) {
    case PState::Run: pose = frame % 14 < 7 ? &stepA : &stepB; break;
    case PState::Jump: pose = &rise; break;
    case PState::Fall: pose = &fall; break;
    case PState::Dash: pose = &dash; break;
    case PState::Attack: pose = &strike; break;
    case PState::Hurt: pose = &hurt; break;
    case PState::Dead: pose = &down; break;
    case PState::Idle: break;
    }
    static constexpr std::array<std::string_view, 2> compact{"HV", "SG"};
    static constexpr std::array<std::string_view, 2> compactDown{"  ", "XL"};
    const auto art = view.tileHeight > 1 ? std::span<const std::string_view>(*pose) :
        player.Alive() ? std::span<const std::string_view>(compact) : std::span<const std::string_view>(compactDown);
    const auto bounds = BoundsFor(view, player.body);
    const int face = player.state == PState::Attack ? player.AttackFacing() : player.facing;
    const Color flash = damageFlash ? C_HERO_HURT : player.Dashing() ? C_HERO_DASH :
                        !player.Alive() ? C_HERO_DOWN : C_NONE;
    PaintSprite(view, bounds, art, face, flash);
}

void DrawEnemy(const Enemy& enemy, const Viewport& view, int frame) {
    using Pose = std::array<std::string_view, 2>;
    static constexpr Pose walkA{"ME ", "TTT"}, walkB{"ME ", "T T"};
    static constexpr Pose wingA{"WEw", " O "}, wingB{" O ", "wEW"};
    static constexpr Pose turret{"MEP", "TT "}, rush{"RER", "TTT"}, guard{"MED", "MTD"};
    std::array<std::string_view, 1> compact{"TE"};
    const Pose* pose = frame % 20 < 10 ? &walkA : &walkB;
    switch (enemy.Glyph()) {
    case 'f': pose = frame % 18 < 9 ? &wingA : &wingB; compact[0] = "WO"; break;
    case 's': pose = &turret; compact[0] = "EP"; break;
    case 'c': pose = &rush; compact[0] = "RE"; break;
    case 'b': pose = &guard; compact[0] = "ED"; break;
    default: break;
    }
    const auto bounds = BoundsFor(view, enemy.body);
    const Color flash = enemy.hurtTime > 0.12f ? C_HERO_HURT :
                        enemy.Telegraph() ? C_DRONE_LENS : C_NONE;
    const auto art = view.tileHeight > 1 ? std::span<const std::string_view>(*pose) :
        std::span<const std::string_view>(compact);
    PaintSprite(view, bounds, art, enemy.direction, flash);
    if (enemy.Telegraph())
        view.Cell(bounds.left + bounds.width / 2, bounds.top - 1, L'!', C_WARN);
    else if (enemy.hp < enemy.maxHp)
        view.Cell(bounds.left + bounds.width / 2, bounds.top - 1,
                  static_cast<wchar_t>(L'0' + enemy.hp), C_GEM);
}

const wchar_t* RunnerStatus(PState state) {
    switch (state) {
    case PState::Idle: return L"待机";
    case PState::Run: return L"奔跑";
    case PState::Jump: return L"起跳";
    case PState::Fall: return L"下落";
    case PState::Dash: return L"冲刺";
    case PState::Attack: return L"斩击";
    case PState::Hurt: return L"受击";
    case PState::Dead: return L"倒下";
    }
    return L"";
}

void DrawHud(const Player& player, const PlayerSkills& skills, int remaining, bool won,
             const FpsCounter& fps, bool overview) {
    wchar_t text[80];
    const int hud = hudStart();
    drawText(hud, L"生命", C_HUD, 2);
    const int healthSlots = std::min(player.maxHp, 5);
    for (int i = 0; i < healthSlots; ++i) {
        const Color color = i < player.hp ? (player.hp == 1 ? C_WARN : C_HEALTH) : C_METER;
        put(8 + i * 2, hud, L'=', color);
        put(9 + i * 2, hud, L'=', color);
    }
    std::swprintf(text, std::size(text), L"%d/%d", player.hp, player.maxHp);
    drawText(hud, text, C_HUD, 19);
    std::swprintf(text, std::size(text), L"微光碎片 %02d/%02d", player.gems, gGemCount);
    drawText(hud, text, C_GEM, columns / 2 - 11);
    std::swprintf(text, std::size(text), L"敌人 %02d/%02d", remaining, gEnemyCount);
    drawText(hud, text, C_HUD, columns / 2 + 9);
    drawText(hud, RunnerStatus(player.state), C_PLAYER, columns - 8);

    struct SkillLabel { const wchar_t* key; const wchar_t* name; Color color; };
    static constexpr SkillLabel labels[] = {
        {L"空格", L"二段跳", C_PLAYER},
        {L"J", L"双段斩", C_SLASH},
        {L"K", L"闪身冲刺", C_PLAYER},
        {L"L", L"微光弹", C_BOLT},
        {L"F", L"震荡脉冲", C_PULSE}
    };
    auto skillColumn = [](int index) { return 1 + index * columns / 5; };
    for (int i = 0; i < 5; ++i) {
        const auto& skill = labels[i];
        const int col = skillColumn(i);
        if (i > 0) {
            put(col - 2, hud + 1, L'|', C_PANEL);
            put(col - 2, hud + 2, L'|', C_PANEL);
        }
        drawText(hud + 1, skill.key, C_MUTED, col);
        drawText(hud + 1, skill.name, skill.color, col + (i == 0 ? 5 : 2));
    }
    drawText(hud + 2, player.AirJumpReady() ? L"二段可用" : L"起跳后再按",
             player.AirJumpReady() ? C_PLAYER : C_MUTED, 1);
    drawText(hud + 2, player.Combo() == 2 && player.AttackElapsed() >= 0 ? L"第二式" : L"再按接斩",
             C_MUTED, skillColumn(1));
    auto cooldown = [&](int col, float seconds, float total, Color color) {
        const int filled = std::clamp(static_cast<int>(std::round((1 - seconds / total) * 5)), 0, 5);
        for (int i = 0; i < 5; ++i)
            put(col + i, hud + 2, i < filled ? L'=' : L'.', i < filled ? color : C_METER);
        if (seconds <= 0) drawText(hud + 2, L"就绪", color, col + 6);
        else {
            std::swprintf(text, std::size(text), L"%.1f 秒", std::ceil(seconds * 10) / 10);
            drawText(hud + 2, text, C_MUTED, col + 6);
        }
    };
    cooldown(skillColumn(2), player.DashCooldown(), DASH_CD, C_PLAYER);
    cooldown(skillColumn(3), skills.BoltCooldown(), BOLT_CD, C_BOLT);
    cooldown(skillColumn(4), skills.PulseCooldown(), PULSE_CD, C_PULSE);
    drawText(hud + 3, won ? L"区域已通过  /  R 重新开始" :
        !player.Alive() ? L"微光熄灭  /  R 重新开始" :
        L"A/D 移动    W/S+L 上下射击    按住 L 连射    R 重开    Q 退出",
        won ? C_EXIT : !player.Alive() ? C_WARN : C_HUD, 1);
    drawText(hud + 4, L"F1 帧率  F2 判定框  F3 无敌", C_MUTED, 1);
    drawText(hud + 4, overview ? L"Z 放大" : L"Z 远景", C_MUTED, 32);
    if (gDebug.fps) {
        std::swprintf(text, std::size(text), L"帧率 %.0f", fps.fps);
        drawText(hud + 4, text, C_MUTED, 43);
    }
    if (gDebug.god) drawText(hud + 4, L"无敌已开启", C_GEM, columns - 12);
}
}
int RunMicroLight(int argc, char** argv, const std::string& levelPath) {
    char error[160]{};
    const auto parsed = DebugParseArgs(argc, argv, gDebug, error, sizeof(error));
    if (parsed == DebugParse::Help) {
        DebugPrintUsage(argv[0]);
        std::cout << "  --menu                mode selection\n"
                     "  --play [--level FILE] play Micro Light\n"
                     "  --classic [FILE]      play the classic map\n"
                     "  --editor [FILE]       level editor\n"
                     "  --check [FILE]        validate a map\n"
                     "  --debug               debug console\n";
        return 0;
    }
    if (parsed == DebugParse::Error) { std::cerr << error << '\n'; return 2; }
    LevelData editedLevel;
    const LevelData* selectedLevel = nullptr;
    if (!levelPath.empty()) {
        std::vector<LevelError> errors;
        if (!LevelLoader(LEVEL_W, LEVEL_H).Load(levelPath, editedLevel, errors)) {
            std::cerr << "关卡加载失败: " << levelPath << '\n' << FormatErrors(errors);
            return 1;
        }
        selectedLevel = &editedLevel;
    }
    if (!loadLevel(selectedLevel)) return 1;
    const char* rows[MAP_H];
    for (int y = 0; y < MAP_H; ++y) rows[y] = gMap[y];
    const TileMapView map{gMapWidth, MAP_H, rows};
    Player player;
    PlayerSkills skills;
    Effects effects;
    float cameraX = 0, cameraY = 0, shake = 0, hurtFlash = 0;
    bool cameraChanged = true, overview = false;
    std::array<std::unique_ptr<Enemy>, MAX_ENEMIES> owned;
    std::array<Enemy*, MAX_ENEMIES> enemies{};
    bool won = false;
    auto restart = [&]() {
        loadLevel(selectedLevel);
        // Map markers specify foot tile; a 1.8-tile player must start higher.
        player.Reset(static_cast<float>(gSpawnX), gSpawnY + 1.0f - PLAYER_H);
        player.gems = gDebug.giveN;
        player.DebugGod(gDebug.god);
        skills = {};
        effects = {};
        cameraChanged = true;
        shake = hurtFlash = 0;
        if (gDebug.tpX >= 0) {
            Body target = player.body;
            target.x = static_cast<float>(gDebug.tpX);
            target.y = static_cast<float>(gDebug.tpY);
            if (!OverlapSolid(map, target.x, target.y, target.w, target.h))
                player.DebugSetPos(target.x, target.y);
        }
        for (int i = 0; i < gEnemyCount; ++i) {
            const auto& s = gEnemies[i];
            if (s.kind == 'f') owned[i] = std::make_unique<Flyer>(static_cast<float>(s.x), static_cast<float>(s.y));
            else if (s.kind == 's') owned[i] = std::make_unique<Shooter>(static_cast<float>(s.x), static_cast<float>(s.y));
            else if (s.kind == 'c') owned[i] = std::make_unique<Charger>(static_cast<float>(s.x), static_cast<float>(s.y));
            else if (s.kind == 'b') owned[i] = std::make_unique<Guard>(static_cast<float>(s.x), static_cast<float>(s.y));
            else owned[i] = std::make_unique<Walker>(static_cast<float>(s.x), static_cast<float>(s.y));
            enemies[i] = owned[i].get();
        }
        won = false;
    };
    restart();
    // --frames deliberately runs without rendering or wall-clock delays.
    const bool headless = gDebug.runFrames > 0;
    std::unique_ptr<ConsoleSession> console;
    if (!headless) console = std::make_unique<ConsoleSession>();
    ConsoleKeyboard keyboard(!headless);
    if (console && console->valid && !keyboard.Available()) {
        std::cerr << "Cannot read console keyboard input.\n";
        return 1;
    }
    auto last = std::chrono::steady_clock::now();
    double accumulator = 0;
    float hitstop = 0;
    int frames = 0;
    double renderTime = 0;
    Input pending;
    FpsCounter fps;
    while (!headless || frames < gDebug.runFrames) {
        if (headless) accumulator += STEP;
        else {
            keyboard.Poll();
            if (keyboard.Pressed('Q') || keyboard.Pressed(VK_ESCAPE)) break;
            const auto now = std::chrono::steady_clock::now();
            accumulator += std::min(0.25, std::chrono::duration<double>(now - last).count());
            renderTime += std::chrono::duration<double>(now - last).count();
            last = now;
            pending.left = keyboard.Held('A') || keyboard.Held(VK_LEFT);
            pending.right = keyboard.Held('D') || keyboard.Held(VK_RIGHT);
            pending.jumpHeld = keyboard.Held(VK_SPACE);
            pending.jumpPressed |= keyboard.Pressed(VK_SPACE);
            pending.dashPressed |= keyboard.Pressed('K') || keyboard.Pressed(VK_SHIFT);
            pending.attackPressed |= keyboard.Pressed('J');
            pending.fireHeld = keyboard.Held('L');
            pending.firePressed |= keyboard.Pressed('L');
            pending.pulsePressed |= keyboard.Pressed('F');
            pending.aimY = static_cast<int>(keyboard.Held('S') || keyboard.Held(VK_DOWN)) -
                           static_cast<int>(keyboard.Held('W') || keyboard.Held(VK_UP));
            if (keyboard.Pressed('R')) { restart(); hitstop = 0; pending = {}; }
            if (keyboard.Pressed('Z')) { overview = !overview; cameraChanged = true; }
            for (int i = 0; i < 3; ++i) {
                if (keyboard.Pressed(VK_F1 + i)) DebugHotkey(VK_F1 + i, gDebug);
            }
        }
        while (accumulator + 1e-9 >= STEP) {
            accumulator -= STEP; ++frames;
            effects.Update(STEP);
            shake = std::max(0.0f, shake - STEP);
            hurtFlash = std::max(0.0f, hurtFlash - STEP);
            if (hitstop > 0) { hitstop = std::max(0.0f, hitstop - STEP); continue; }
            player.DebugGod(gDebug.god);
            if (!won && player.Alive()) {
                const bool wasGrounded = player.body.onGround;
                const float oldVy = player.body.vy;
                player.Update(pending, map, STEP);
                for (int i = 0; i < gEnemyCount; ++i) enemies[i]->Update(player, map, STEP);
                const auto ranged = skills.Update(pending, player, map, enemies.data(), gEnemyCount, STEP);
                const auto melee = Combat::Resolve(player, enemies.data(), gEnemyCount, map);
                const float cx = player.body.x + player.body.w / 2;
                const float feet = player.body.y + player.body.h - 0.04f;
                hitstop = std::max(ranged.hitstop, melee.hitstop);
                if (!headless) {
                    effects.Hit(ranged); effects.Hit(melee);
                    if (melee.hits || ranged.kills) shake = 0.09f;
                    if (melee.playerHurt) {
                        shake = hurtFlash = 0.20f;
                        effects.Burst(cx, feet - 0.8f, C_ENEMY, 12, '*');
                    }
                    if (skills.Fired()) effects.Burst(cx, feet - 0.49f, C_BOLT, 4, '.');
                    if (player.TookAirJump()) effects.Burst(cx, feet, C_BOLT, 10, '+');
                    if (!wasGrounded && player.body.onGround && oldVy > 7)
                        effects.Burst(cx, feet, C_PLAT, 7, '.');
                    if (player.Dashing() && frames % 2 == 0)
                        effects.Add(cx - player.facing * 0.65f, feet - 0.7f, 0, 0, 0.17f, '=', C_TRAIL);
                    if (player.body.onGround && std::fabs(player.body.vx) > 6 && frames % 5 == 0)
                        effects.Add(cx, feet, -player.body.vx * 0.2f, -0.5f, 0.18f, '.', C_PLAT);
                }
                for (int i = 0; i < gGemCount; ++i) {
                    auto& gem = gGems[i];
                    if (!gem.taken && AabbOverlap(player.body.x, player.body.y, player.body.w,
                        player.body.h, static_cast<float>(gem.x), static_cast<float>(gem.y), 1, 1)) {
                        gem.taken = true; ++player.gems; --gGemLeft;
                        if (!headless) effects.Burst(gem.x + 0.5f, gem.y + 0.5f, C_GEM, 8, '+');
                    }
                }
                const int px = static_cast<int>(player.body.x + player.body.w / 2);
                const int py = static_cast<int>(player.body.y + player.body.h - 0.01f);
                won = map.at(px, py) == 'E';
            }
            pending.jumpPressed = pending.dashPressed = pending.attackPressed = false;
            pending.firePressed = pending.pulsePressed = false;
        }
        if (headless) continue;
        if (renderTime < 1.0 / 30.0) { Sleep(1); continue; }
        renderTime = std::fmod(renderTime, 1.0 / 30.0);
        if (!console->Fit(overview, cameraChanged)) { Sleep(1); continue; }
        clearFB();
        const int sx = overview ? 2 : columns >= 104 ? 4 : 3;
        const int sy = overview ? 1 : 2;
        const int maxX = std::max(0, map.w * sx - columns);
        const int maxY = std::max(0, MAP_H * sy - (hudStart() - 1));
        const auto& followed = player.body;
        const float targetX = std::clamp((followed.x + followed.w * 0.5f +
            followed.vx * 0.19f) * sx - columns * 0.44f, 0.0f, static_cast<float>(maxX));
        const float targetY = std::clamp((followed.y + followed.h + followed.vy * 0.027f) *
            sy - (hudStart() - 1) * 0.75f, 0.0f, static_cast<float>(maxY));
        const float blend = cameraChanged ? 1.0f : 0.24f;
        cameraX += (targetX - cameraX) * blend;
        cameraY += (targetY - cameraY) * blend;
        cameraChanged = false;
        const int jolt = shake > 0 ? (frames % 4 < 2 ? 1 : -1) : 0;
        const Viewport view{sx, sy, std::clamp(static_cast<int>(std::round(cameraX)) + jolt, 0, maxX),
                                    std::clamp(static_cast<int>(std::round(cameraY)), 0, maxY)};
        auto point = [&](float x, float y, wchar_t glyph, Color color) { view.Point(x, y, glyph, color); };
        DrawTerrain(view);
        for (int i = 0; i < gGemCount; ++i) {
            const auto& gem = gGems[i];
            if (!gem.taken) {
                const float y = static_cast<float>(gem.y);
                point(static_cast<float>(gem.x), y, '<', C_GEM);
                point(gem.x + 0.5f, y, '>', C_GEM);
                if ((frames + gem.x * 3) % 46 < 9) point(gem.x + 0.5f, y - 1, '.', C_GEM);
            }
        }
        auto drawBolt = [&](const Bullet& shot, Color color) {
            if (!shot.active) return;
            const auto& b = shot.body;
            const float x = b.x + b.w / 2, y = b.y + b.h / 2;
            const bool vertical = std::fabs(b.vy) > std::fabs(b.vx);
            const float dir = (vertical ? b.vy : b.vx) > 0 ? 1.0f : -1.0f;
            point(x, y, vertical ? (dir > 0 ? 'v' : '^') : (dir > 0 ? '>' : '<'), color);
            point(x - (vertical ? 0 : dir * 0.5f), y - (vertical ? dir : 0),
                  vertical ? '|' : '-', color);
            if (color == C_BOLT)
                point(x - (vertical ? 0 : dir), y - (vertical ? dir * 2 : 0), '.', C_TRAIL);
        };
        int remaining = 0;
        for (int i = 0; i < gEnemyCount; ++i) {
            const auto* enemy = enemies[i];
            if (!enemy->Alive()) continue;
            ++remaining;
            DrawEnemy(*enemy, view, frames);
            if (const auto* s = dynamic_cast<const Shooter*>(enemy))
                for (const auto& shot : s->bullets) drawBolt(shot, C_WARN);
        }
        for (const auto& shot : skills.Bolts()) drawBolt(shot, C_BOLT);
        if (skills.PulseRemaining() > 0) {
            const float radius = 0.5f + PULSE_RADIUS * (1 - skills.PulseRemaining() / PULSE_TIME);
            for (int i = 0; i < 24; ++i) {
                const float angle = i * 6.2831853f / 24;
                point(skills.PulseX() + std::cos(angle) * radius,
                      skills.PulseY() + std::sin(angle) * radius, i % 3 == 0 ? '+' : '.', C_PULSE);
            }
        }
        const float swing = player.AttackElapsed();
        if (swing >= 0) {
            const Body attack = player.AttackBox();
            const int dir = player.AttackFacing();
            const float edge = dir > 0 ? attack.x : attack.x + attack.w;
            if (player.AttackActive()) {
                const float t = (swing - ATK_WINDUP) / ATK_ACTIVE;
                const float sweep = player.Combo() == 1 ? t : 1 - t;
                point(edge + dir * 0.4f, attack.y + sweep * attack.h, dir > 0 ? '/' : '\\', C_SLASH);
                point(edge + dir * (attack.w - 0.13f), attack.y + sweep * attack.h, ')', C_FLASH);
                point(edge + dir * 0.8f, attack.y + (1 - sweep) * attack.h, '.', C_SLASH);
            } else if (swing < ATK_WINDUP)
                point(edge + dir * 0.3f, attack.y, '+', C_GEM);
        }
        effects.Draw(view);
        DrawRunner(player, view, frames, hurtFlash > 0 && frames % 6 < 3);
        if (gDebug.boxes) {
            auto outline = [&](const Body& box) {
                DebugCell cells[64];
                const DebugRect scaled{box.x * sx - view.left, box.y * sy - view.top,
                                       box.w * sx, box.h * sy};
                const int n = DebugRectOutline(scaled, 0, columns, hudStart() - 1, cells, 64);
                for (int i = 0; i < n; ++i)
                    view.Cell(cells[i].sx, cells[i].sy + 1, cells[i].ch, C_WARN);
            };
            outline(player.body);
            if (player.AttackActive()) outline(player.AttackBox());
        }
        for (int x = 0; x < columns; ++x) put(x, 0, L' ', C_HEADER);
        drawText(0, L"微 光", C_HEADER, 2);
        drawText(0, L"/ 旧城配电站", C_HEADER, 10);
        drawText(0, L"绿色出口 >>", C_HEADER, columns - 14);
        DebugFpsFrame(fps);
        DrawHud(player, skills, remaining, won, fps, overview);
        flushFB(console->output, console->valid);
        Sleep(1);
    }
    if (headless) std::cout << "HEADLESS DONE frames=" << frames << " hp=" << player.hp << '\n';
    return 0;
}
