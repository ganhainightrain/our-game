// 由李松原在ai辅助下完成。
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
#include <vector>
#include "skills.h"
#include "game_debug.h"
#include "debug.h"
#include "game_console.h"
#include "level.h"
#include "micro_light.h"
#include "campaign.h"
#include "warden.h"
using namespace std;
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
static char gMap[MAP_H][MAP_W + 1];
static int gMapWidth = MAP_W;
enum Color : unsigned char {
    C_NONE, C_WALL, C_PLAT, C_PLAYER, C_ENEMY, C_FLY, C_GEM, C_EXIT,
    C_HUD, C_WARN, C_TRAIL, C_BOLT, C_SLASH, C_PULSE, C_BACK, C_FLASH,
    C_DEPTH, C_RIB, C_WINDOW, C_EDGE, C_STEEL,
    C_PANEL, C_HEADER, C_MUTED, C_METER, C_HEALTH,
    C_HOOD, C_VISOR, C_ARMOR, C_CAPE, C_SCARF, C_BOOT,
    C_HERO_DASH, C_HERO_HURT, C_HERO_DOWN, C_SIGNAL,
    C_DRONE_SHELL, C_DRONE_LENS, C_DRONE_DUCT, C_DRONE_SHIELD, C_DRONE_JET,
    C_PUMP, C_PUMP_PLAT, C_DOME, C_DOME_PLAT, C_DUCT, C_DUCT_PLAT,
    C_FORGE, C_FORGE_PLAT, C_ARCHIVE, C_ARCHIVE_PLAT, C_CORE, C_CORE_PLAT,
    C_BLAST_MARK, C_BLAST_FIRE, C_BLAST_FLASH, C_COUNT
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
    L"38;5;153;48;5;24", L"38;5;232;48;5;177",
    L"38;5;24;48;5;17", L"38;5;81;48;5;23",
    L"38;5;58;48;5;22", L"38;5;114;48;5;58",
    L"38;5;60;48;5;17", L"38;5;111;48;5;60",
    L"38;5;94;48;5;52", L"38;5;215;48;5;94",
    L"38;5;60;48;5;53", L"38;5;183;48;5;60",
    L"38;5;89;48;5;53", L"38;5;219;48;5;89",
    L"38;5;208;48;5;52", L"38;5;214;48;5;124", L"38;5;231;48;5;202"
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
static int glyphWidth(wchar_t ch) {
    return (ch >= L'\u3400' && ch <= L'\u9fff') || (ch >= L'\u3000' && ch <= L'\u303f') ||
           (ch >= L'\uff01' && ch <= L'\uff60') ? 2 : 1;
}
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
    static std::string utf8;
    const int length = WideCharToMultiByte(CP_UTF8, 0, out.data(), static_cast<int>(out.size()),
                                           nullptr, 0, nullptr, nullptr);
    utf8.resize(length);
    WideCharToMultiByte(CP_UTF8, 0, out.data(), static_cast<int>(out.size()),
                        utf8.data(), length, nullptr, nullptr);
    DWORD written = 0;
    WriteFile(output, utf8.data(), static_cast<DWORD>(utf8.size()), &written, nullptr);
}
struct Gem { int x, y; bool taken; int region = 0, index = 0; };
struct EnemySpawn { char kind; int x, y; bool reinforced = false; };

constexpr int WorldEnemies = MAX_ENEMIES * Campaign::Rooms;
static Gem   gGems[32 * Campaign::Rooms];
static int   gGemCount = 0, gGemLeft = 0;
static EnemySpawn gEnemies[WorldEnemies];
static int   gEnemyCount = 0;
static int   gExtraEnemyCount = 0;
static int ActiveEnemyCount() { return gEnemyCount + gExtraEnemyCount; }
static int   gSpawnX = 2, gSpawnY = 15;
static void loadWorld(const Campaign::World& world) {
    gGemCount = gEnemyCount = 0;
    for (int id = 0; id < Campaign::Rooms; ++id) {
        const auto& room = Campaign::Atlas()[id];
        for (int i = 0; i < static_cast<int>(room.shards.size()); ++i) {
            const auto at = room.ToWorld(room.shards[i]);
            gGems[gGemCount++] = {at.x, at.y, world.HasShard(id,i), id, i};
        }
        for (const auto& spawn : room.enemies) {
            const auto at = room.ToWorld(spawn.at);
            gEnemies[gEnemyCount++] = {spawn.kind, at.x, at.y, spawn.reinforced};
        }
    }
    gGemLeft = gGemCount - world.shardCount;
    gSpawnX = world.checkpoint.x; gSpawnY = world.checkpoint.y;
}
static bool loadLevel(const LevelData* editedLevel) {
    gGemCount = gEnemyCount = 0;
    gSpawnX = 2; gSpawnY = 15;
    gMapWidth = editedLevel ? editedLevel->w : MAP_W;
    if (editedLevel) {
        static_assert(LEVEL_W <= MAP_W && LEVEL_H == MAP_H);
        if (!editedLevel->Usable() || editedLevel->w != LEVEL_W || editedLevel->h != LEVEL_H) return false;
        for (const auto& row : editedLevel->rows)
            if (row.size() != LEVEL_W) return false;
        static_assert(LEVEL_MAX_GEMS <= std::size(gGems) && LEVEL_MAX_ENEMIES <= MAX_ENEMIES);
        for (int y = 0; y < MAP_H; ++y)
            std::copy_n(editedLevel->rows[y].c_str(), editedLevel->w + 1, gMap[y]);
        gSpawnX = editedLevel->spawnX;
        gSpawnY = editedLevel->spawnY;
        for (const auto& gem : editedLevel->gems) {
            if (gGemCount >= LEVEL_MAX_GEMS) break;
            gGems[gGemCount++] = {gem.x, gem.y, false};
        }
        for (const auto& enemy : editedLevel->enemies) {
            if (gEnemyCount >= LEVEL_MAX_ENEMIES) break;
            gEnemies[gEnemyCount++] = {enemy.kind, enemy.x, enemy.y};
        }
        gGemLeft = gGemCount;
        return true;
    }
    for (int y = 0; y < MAP_H; ++y) {
        int len = (int)strlen(MAP[y]);
        if (len != MAP_W) {
            cout << "MAP 第 " << y << " 行有 " << len
                << " 个字符，应该是 " << MAP_W << "\n";
            return false;
        }
        strncpy_s(gMap[y], MAP[y], MAP_W);
        gMap[y][MAP_W] = '\0';
    }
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
                    gEnemies[gEnemyCount].reinforced = false;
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
        std::cout << "\x1b[0m\x1b[2J\x1b[H\x1b[?7h\x1b[?25h" << std::flush;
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

void DrawTerrain(const Viewport& view, const TileMapView& map, int region, int frame) {
    static constexpr Color depth[] = {C_DEPTH,C_PUMP,C_DOME,C_DUCT,C_FORGE,C_ARCHIVE,C_CORE,
                                      C_DUCT,C_DOME,C_ARCHIVE,C_FORGE};
    static constexpr Color ledge[] = {C_PLAT,C_PUMP_PLAT,C_DOME_PLAT,C_DUCT_PLAT,C_FORGE_PLAT,
                                      C_ARCHIVE_PLAT,C_CORE_PLAT,C_DUCT_PLAT,C_DOME_PLAT,
                                      C_ARCHIVE_PLAT,C_FORGE_PLAT};
    static_assert(std::size(depth) == Campaign::Rooms && std::size(ledge) == Campaign::Rooms);
    const int sx = view.tileWidth, sy = view.tileHeight;
    const int right = std::min(map.w, (view.left + columns + sx - 1) / sx);
    const int bottom = std::min(map.h, (view.top + hudStart() - 1 + sy - 1) / sy);
    for (int y = view.top / sy; y < bottom; ++y) {
        for (int x = view.left / sx; x < right; ++x) {
            const int zone = region < 0 ? 0 : Campaign::RegionAt(static_cast<float>(x),static_cast<float>(y));
            const int palette = zone >= 0 ? zone : region;
            const char tile = map.at(x,y);
            const int col = x * sx - view.left;
            const int row = 1 + y * sy - view.top;
            if (tile == '~' || tile == 'G' || tile == 'X' || tile == '^') {
                const Color color = tile == '~' || tile == '^' ? C_WARN : tile == 'G' ? C_BOLT : C_PULSE;
                for (int i = 0; i < sy; ++i)
                    for (int j = 0; j < sx; ++j) {
                        const wchar_t glyph = tile == '^' ? (i == sy - 1 && j % 2 == 0 ? L'^' : L' ') :
                            tile == '~' ? ((i+j+frame/3)%3 ? L'>' : L'-') :
                            tile == 'G' ? (i ? L'|' : L'=') : ((i+j+y)%3 ? L'#' : L'\\');
                        if (glyph != L' ') view.Cell(col+j,row+i,glyph,color);
                    }
            } else if (tile == '#') {
                const bool top = map.at(x,y-1) != '#';
                const bool start = x % 5 == 0 || map.at(x-1,y) != '#';
                for (int i = 0; i < sy; ++i)
                    for (int j = 0; j < sx; ++j) {
                        const bool lip = top && i == 0;
                        const wchar_t glyph = lip ? (start && j == 0 ? L'+' : L'=') :
                            start && j == 0 ? L'|' : (x % 7 == 3 && j == sx / 2 ? L':' : L' ');
                        view.Cell(col + j, row + i, glyph, lip ? C_EDGE : C_STEEL);
                    }
            } else if (tile == '=') {
                for (int j = 0; j < sx; ++j) {
                    const bool start = j == 0 && map.at(x-1,y) != '=';
                    const bool end = j == sx - 1 && map.at(x+1,y) != '=';
                    view.Cell(col + j, row, start ? L'[' : end ? L']' : L'-', ledge[palette]);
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
                            view.Cell(col + j, row + i,
                                      panel == 0 && j == 0 ? L'|' :
                                      palette == 5 && i == 0 && y % 3 == 0 ? L'-' : L' ',
                                      panel == 0 && j == 0 ? C_RIB : depth[palette]);
                    if (window) {
                        const wchar_t glyph = palette == 1 ? L'~' : palette == 2 ? L':' :
                            palette == 3 ? ((frame/10+bay)%2 ? L'/' : L'\\') :
                            palette == 4 || palette == 6 ? (frame/12%2 ? L'+' : L'.') : L'.';
                        view.Cell(col + sx / 2,row,glyph,palette ? depth[palette] : C_WINDOW);
                    }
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
    void Eruption(const Body& zone) {
        const float x = zone.x + zone.w/2, y = zone.y + zone.h - 0.25f;
        for (int i = 0; i < 28; ++i) {
            const float angle = 3.14159f * (i + 0.5f) / 28;
            const float speed = 4.5f + 0.95f*(i%7);
            Add(x,y,std::cos(angle)*speed,-std::sin(angle)*speed,
                0.24f+0.05f*(i%6),i%3==0 ? '*' : '+',i%3==0 ? C_BLAST_FLASH : C_BLAST_FIRE);
        }
        for (int i = 0; i < 10; ++i)
            Add(x,y,(i-4.5f)*2.2f,-1.2f,0.54f,'.',C_BLAST_MARK);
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
    static constexpr std::array<std::string_view,4> bossPlate{" DMMMMD ", "DDMERMDD", "DRMMMMRD", "T T  T T"};
    static constexpr std::array<std::string_view,4> bossOpen{" MMMMMM ", "MREGEREM", "DMMGGMMD", "T T  T T"};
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
    if (enemy.Glyph() == 'B') {
        const Color flash = enemy.hurtTime > 0.12f ? C_HERO_HURT :
                            enemy.Telegraph() && frame % 8 < 4 ? C_DRONE_LENS : C_NONE;
        PaintSprite(view,bounds,enemy.Vulnerable() ? bossOpen : bossPlate,enemy.direction,flash);
        if (enemy.Telegraph())
            for (int i=-1;i<=1;++i) view.Cell(bounds.left+bounds.width/2+i,bounds.top-1,L'!',C_WARN);
        return;
    }
    const Color flash = enemy.hurtTime > 0.12f ? C_HERO_HURT :
                        enemy.Telegraph() ? C_DRONE_LENS : C_NONE;
    const auto art = view.tileHeight > 1 ? std::span<const std::string_view>(*pose) :
        std::span<const std::string_view>(compact);
    PaintSprite(view, bounds, art, enemy.direction, flash);
    if (enemy.Reinforced())
        view.Cell(bounds.left,bounds.top-1,L'^',C_BLAST_MARK);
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

std::wstring FormatTime(std::chrono::steady_clock::duration time, bool fraction = false) {
    const long long milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(time).count();
    const long long minutes = milliseconds / 60000, seconds = milliseconds / 1000 % 60;
    wchar_t text[32];
    if (fraction)
        std::swprintf(text,std::size(text),L"%02lld:%02lld.%02lld",minutes,seconds,milliseconds/10%100);
    else
        std::swprintf(text,std::size(text),L"%02lld:%02lld",minutes,seconds);
    return text;
}

void DrawHud(const Player& player, const PlayerSkills& skills, int remaining, bool won,
             const FpsCounter& fps, bool overview, const Campaign::World* world,
             const Warden* boss, const wchar_t* notice) {
    wchar_t text[80];
    const int hud = hudStart();
    drawText(hud, L"生命", C_HUD, 2);
    const int healthSlots = std::min(player.maxHp, 7);
    const int filledHealth = player.Alive() ? std::max(1,player.hp*healthSlots/player.maxHp) : 0;
    for (int i = 0; i < healthSlots; ++i) {
        const Color color = i < filledHealth ? (player.hp == 1 ? C_WARN : C_HEALTH) : C_METER;
        put(8 + i * 2, hud, L'=', color);
        put(9 + i * 2, hud, L'=', color);
    }
    std::swprintf(text, std::size(text), L"%d/%d", player.hp, player.maxHp);
    drawText(hud, text, C_HUD, 23);
    if (world) std::swprintf(text, std::size(text), L"微光碎片 %02d", player.gems);
    else std::swprintf(text, std::size(text), L"微光碎片 %02d/%02d", player.gems, gGemCount);
    drawText(hud, text, C_GEM, columns / 2 - 11);
    std::swprintf(text, std::size(text), L"敌人 %02d/%02d", remaining, ActiveEnemyCount());
    drawText(hud, text, C_HUD, columns / 2 + 9);
    if (world) drawText(hud,FormatTime(world->playedTime).c_str(),C_HUD,columns-18);
    drawText(hud, RunnerStatus(player.state), C_PLAYER, columns - 8);

    struct SkillLabel { const wchar_t* key; const wchar_t* name; Color color; };
    static constexpr SkillLabel labels[] = {
        {L"J", L"双段斩", C_SLASH},
        {L"空格", L"二段跳", C_PLAYER},
        {L"K", L"闪身冲刺", C_PLAYER},
        {L"L", L"微光弹", C_BOLT},
        {L"F", L"震荡脉冲", C_PULSE}
    };
    static constexpr Ability requirements[] = {
        Ability{},Ability::AirJump,Ability::Dash,Ability::Bolt,Ability::Pulse
    };
    int n = 0, skillX[5]{};
    for (const auto a : requirements)
        if (a == Ability{} || Has(player.abilities,a)) ++n;
    for (int i = 0, shown = 0; i < 5; ++i) {
        if (requirements[i] != Ability{} && !Has(player.abilities,requirements[i])) continue;
        const auto& skill = labels[i];
        const int col = 1 + shown * columns / n;
        skillX[i] = col;
        if (shown++ > 0) {
            put(col - 2, hud + 1, L'|', C_PANEL);
            put(col - 2, hud + 2, L'|', C_PANEL);
        }
        drawText(hud + 1, skill.key, C_MUTED, col);
        drawText(hud + 1, skill.name, skill.color, col + (i == 1 ? 5 : 2));
    }
    if (skillX[1])
        drawText(hud + 2, player.AirJumpReady() ? L"二段可用" : L"起跳后再按",
                 player.AirJumpReady() ? C_PLAYER : C_MUTED, skillX[1]);
    drawText(hud + 2, player.Combo() == 2 && player.AttackElapsed() >= 0 ? L"第二式" : L"再按接斩",
             C_MUTED, skillX[0]);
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
    if (skillX[2]) cooldown(skillX[2], player.DashCooldown(), DASH_CD, C_PLAYER);
    if (skillX[3]) cooldown(skillX[3], skills.BoltCooldown(), player.BoltInterval(), C_BOLT);
    if (skillX[4]) cooldown(skillX[4], skills.PulseCooldown(), player.PulseInterval(), C_PULSE);
    if (won) drawText(hud + 3, world ? L"灯塔已重启。雾中亮起了引路灯。" : L"区域已通过", C_EXIT, 1);
    else if (!player.Alive()) drawText(hud + 3, L"微光熄灭  /  R 从当前检查点重试", C_WARN, 1);
    else if (boss && boss->Alive() && boss->Fighting()) {
        drawText(hud + 3,boss->Tell(),boss->Vulnerable() ? C_EXIT : C_WARN,1);
        if (const int direction = boss->ChargeWarningDirection())
            drawText(hud + 3,direction > 0 ? L">>>>" : L"<<<<",C_BLAST_MARK,columns-6);
    }
    else if (notice && *notice) drawText(hud + 3, notice, C_WARN, 1);
    else if (boss && boss->Alive()) drawText(hud + 3,boss->Tell(),boss->Vulnerable() ? C_EXIT : C_WARN,1);
    else drawText(hud + 3,world ? world->Objective() : L"A/D 移动  空格跳  J 攻击  W/S+L 瞄准  Q 退出",C_HUD,1);
    drawText(hud + 4, world ? L"A/D 移动  空格跳  E 互动  Tab 区域图  R 重试  Q 退出" :
        L"F1 帧率  F2 判定框  F3 无敌  F5 GM", C_MUTED, 1);
    if (!world) drawText(hud + 4, overview ? L"Z 放大" : L"Z 远景", C_MUTED, 39);
    if (world && Has(player.abilities,Ability::Bolt) && !gDebug.god)
        drawText(hud + 4, L"W/S+L 瞄准", C_MUTED, columns - 13);
    if (gDebug.fps) {
        std::swprintf(text, std::size(text), L"帧率 %.0f", fps.fps);
        drawText(hud + 4, text, C_MUTED, columns - 24);
    }
    if (gDebug.god) drawText(hud + 4, L"无敌已开启", C_GEM, columns - 12);
}

Color PickupColor(const Campaign::Pickup& item) {
    switch (item.ability) {
    case Ability::AirJump: return C_PLAYER;
    case Ability::Bolt: return C_BOLT;
    case Ability::Dash: return C_HERO_DASH;
    case Ability::Pulse: return C_PULSE;
    default: break;
    }
    switch (item.upgrade) {
    case Upgrade::DashCoil: return C_HERO_DASH;
    case Upgrade::Lens: case Upgrade::Emitter: return C_BOLT;
    case Upgrade::Blade: return C_SLASH;
    case Upgrade::Resonator: case Upgrade::Capacitor: return C_PULSE;
    case Upgrade::Vitality: return C_GEM;
    }
    return C_GEM;
}
void DrawLandmarks(const Campaign::World& world, const Viewport& view, int frame) {
    auto mark = [&](Campaign::Cell c, wchar_t sign, Color color) {
        view.Point(c.x + 0.5f,c.y + 0.70f,sign,color);
    };
    struct Sign { Campaign::Cell at; const wchar_t* text; Color color; };
    static constexpr Sign signs[] = {
        {{80,32},L"< 档案",C_MUTED}, {{140,32},L"泵房 >",C_HUD},
        {{209,33},L"上行断梯",C_HUD}, {{250,12},L"卷闸感应灯",C_BOLT},
        {{185,34},L"蓄水支井",C_HUD}, {{342,10},L"工坊 >",C_HUD},
        {{322,30},L"< 继电间",C_HUD}, {{251,54},L"下行熔渣仓",C_WARN},
        {{309,13},L"送风口",C_WARN}, {{327,10},L"下行铸炉",C_HUD},
        {{231,55},L"< 回水廊",C_HUD}, {{126,54},L"上通配电站",C_HUD},
        {{20,32},L"下行电缆井",C_HUD}, {{29,33},L"E 战前存档",C_EXIT},
        {{65,55},L"灯塔复位",C_HUD}
    };
    for (const auto& sign : signs) {
        const int y = view.Y(static_cast<float>(sign.at.y));
        int x = view.X(sign.at.x + 0.5f) - static_cast<int>(std::wcslen(sign.text));
        for (const wchar_t* ch = sign.text; *ch; x += glyphWidth(*ch), ++ch)
            view.Cell(x,y,*ch,sign.color);
    }
    for (int id = 0; id < Campaign::Rooms; ++id) {
        const auto& room = Campaign::Atlas()[id];
        if (room.station) mark(room.ToWorld(*room.station),L'+',C_EXIT);
        mark(room.ToWorld(room.log),L'?',C_HUD);
        for (int i = 0; i < static_cast<int>(room.pickups.size()); ++i) {
            if (!world.CanTakePickup(id,i)) continue;
            const auto& item = room.pickups[i];
            const auto at = room.ToWorld(item.at);
            const int x = view.X(at.x + 0.5f), y = view.Y(at.y + 0.65f);
            const Color color = PickupColor(item);
            view.Cell(x-2,y,L'[',color);
            view.Cell(x-1,y,L'<',color);
            view.Cell(x,y,L'*',C_FLASH);
            view.Cell(x+1,y,L'>',color);
            view.Cell(x+2,y,L']',color);
            view.Cell(x+(frame%18<9 ? -3 : 3),y-1,L'+',color);
            const auto* name = Campaign::PickupName(item);
            int col = x - static_cast<int>(std::wcslen(name));
            for (; *name; col += glyphWidth(*name), ++name) view.Cell(col,y-2,*name,color);
        }
        for (int i = 0; i < static_cast<int>(room.circuits.size()); ++i) {
            const auto& c = room.circuits[i];
            const auto at = room.ToWorld(c.at);
            const bool lit = world.IsLive(id,i);
            const Color color = lit ? C_EXIT : c.trigger == Campaign::Trigger::Bolt ? C_BOLT : C_PULSE;
            mark(at,lit ? L'o' : c.trigger == Campaign::Trigger::Bolt ? L'@' : L'O',color);
            if (!lit) {
                const int x = view.X(at.x + 0.5f), y = view.Y(at.y + 0.7f);
                view.Cell(x-1,y,L'(',color);
                view.Cell(x+1,y,L')',color);
                if (frame % 24 < 12) view.Cell(x,y-1,L'!',color);
            }
        }
    }
    mark(Campaign::BossCheckpoint,L'+',C_EXIT);
    mark(Campaign::RestartTerminal,L'E',world.bossDown ? C_EXIT : C_WARN);
}

void DrawBossAttack(const Warden& boss, const Viewport& view, int frame) {
    if (const int direction = boss.ChargeWarningDirection()) {
        const auto bounds = BoundsFor(view,boss.body);
        const int edge = direction > 0 ? bounds.left+bounds.width : bounds.left-1;
        const int row = bounds.top + bounds.height/2;
        for (int i = 0; i < 4; ++i)
            view.Cell(edge+i*direction,row,direction > 0 ? L'>' : L'<',C_BLAST_MARK);
    }
    if (!boss.BlastWarning() && !boss.Blasting()) return;
    for (const auto& zone : boss.BlastZones()) {
        const float x = zone.x + zone.w/2;
        const float ground = zone.y + zone.h;
        const int left = view.X(zone.x), right = view.X(zone.x+zone.w);
        const int row = view.Y(ground-0.12f);
        if (boss.BlastWarning()) {
            for (int col = left; col <= right; ++col)
                view.Cell(col,row,(col-left)%2 ? L'^' : L'-',frame%12<6 ? C_BLAST_MARK : C_WARN);
            view.Cell(left,row-1,L'[',C_BLAST_MARK);
            view.Cell(right,row-1,L']',C_BLAST_MARK);
            view.Cell(view.X(x),row-1,L'!',C_BLAST_MARK);
            continue;
        }
        const float t = std::clamp(boss.BlastProgress(),0.0f,1.0f);
        const Color color = t < 0.22f ? C_BLAST_FLASH : C_BLAST_FIRE;
        for (int i = 0; i <= 24; ++i) {
            const float angle = i * 3.14159f / 24;
            const float radius = zone.w*(0.20f+0.47f*t);
            view.Point(x + std::cos(angle)*radius,ground-0.18f-std::sin(angle)*radius,
                       i%3==0 ? L'*' : L'+',color);
        }
        if (t < 0.30f)
            for (int i = 1; i <= 4; ++i)
                view.Point(x,ground-0.5f*i,i%2==0 ? L'X' : L'*',C_BLAST_FLASH);
    }
}

void DrawAtlas(const Campaign::World& world) {
    for (int y=2;y<17 && y<hudStart();++y)
        for (int x=2;x<std::min(columns-2,78);++x) put(x,y,L' ',C_PANEL);
    drawText(2,L"旧城管网     > 当前    + 已探索    Tab 关闭",C_HEADER,5);
    auto zone = [&](int id, int x, int y) {
        const wchar_t mark = world.region == id ? L'>' : world.Visited(id) ? L'+' : L'.';
        const Color color = world.region == id ? C_PLAYER : world.Visited(id) ? C_HUD : C_MUTED;
        put(x,y,mark,color);
        drawText(y,Campaign::Atlas()[id].name,color,x+2);
    };
    zone(Campaign::Dome,37,5); zone(Campaign::Duct,60,5);
    drawText(5,L"--------",C_PLAT,50);
    put(43,6,L'|',C_PLAT); put(67,6,L'|',C_PLAT); put(67,7,L'|',C_PLAT);
    zone(Campaign::Archive,5,7); zone(Campaign::Hub,21,7); zone(Campaign::Pump,39,7);
    drawText(7,L"----",C_PLAT,17); drawText(7,L"----",C_PLAT,33);
    put(11,8,L'|',C_PLAT); put(27,8,L'|',C_PLAT); put(67,8,L'|',C_PLAT);
    zone(Campaign::Core,5,9); zone(Campaign::Furnace,60,9);
    drawText(9,world.IsLive(Campaign::Furnace,0) ?
             L"+----------- 回水廊 --------------" : L"x----------- 回水廊 --------------",C_PLAT,27);
    drawText(11,L"泵房上行",C_MUTED,5); zone(Campaign::Cistern,16,11);
    drawText(11,L"风井东侧",C_MUTED,38); zone(Campaign::Workshop,49,11);
    drawText(13,L"风井西壁",C_MUTED,5); zone(Campaign::Relay,16,13);
    drawText(13,L"铸炉下层",C_MUTED,38); zone(Campaign::Slag,49,13);
    drawText(15,world.Objective(),C_HUD,5);
}
void DrawBossBar(const Warden& boss) {
    constexpr int width=25;
    const int x=columns-width-18;
    drawText(0,L"守灯核心",C_HEADER,x-10);
    for (int i=0;i<width;++i)
        put(x+i,0,i*boss.maxHp < boss.hp*width ? L'=' : L'.',
            boss.Vulnerable() ? C_EXIT : C_WARN);
    wchar_t text[30];
    std::swprintf(text,std::size(text),L"阶段 %d  %02d/%02d",boss.Phase(),boss.hp,boss.maxHp);
    drawText(0,text,C_HEADER,x+width+1);
}

void DrawStory(const Campaign::StoryPanel& story) {
    constexpr int width = 66;
    std::vector<std::wstring> linesOfText;
    for (const wchar_t* line : story.lines) {
        if (!line) break;
        std::wstring row;
        int widthUsed = 0;
        for (; *line; ++line) {
            const int size = glyphWidth(*line);
            if (widthUsed + size > width-8) {
                linesOfText.push_back(row);
                row.clear();
                widthUsed = 0;
            }
            row.push_back(*line);
            widthUsed += size;
        }
        linesOfText.push_back(row);
    }
    const int left = (columns-width)/2, height = static_cast<int>(linesOfText.size())+7;
    const int top = (lines-height)/2;
    for (int y=1;y<lines;++y)
        for (int x=0;x<columns;++x) put(x,y,L' ',C_NONE);
    for (int y=0;y<height;++y)
        for (int x=0;x<width;++x) put(left+x,top+y,L' ',y<3 ? C_HEADER : C_PANEL);
    auto centered = [](int row, const std::wstring& text, Color color) {
        int cells = 0;
        for (const auto ch : text) cells += glyphWidth(ch);
        drawText(row,text.c_str(),color,(columns-cells)/2);
    };
    std::wstring title;
    for (auto ch = story.title; *ch; ++ch) {
        if (!title.empty()) title += L"  ";
        title += *ch;
    }
    centered(top+1,title,C_HEADER);
    for (int i=0;i<static_cast<int>(linesOfText.size());++i)
        centered(top+4+i,linesOfText[i],C_HUD);
    centered(top+height-2,L"按任意键继续",C_GEM);
}

void DrawEnding(const Campaign::World& world) {
    constexpr int width = 62, height = 11;
    const int left = (columns-width)/2, top = (hudStart()-height)/2;
    for (int y=0;y<height;++y)
        for (int x=0;x<width;++x) put(left+x,top+y,L' ',y==0 ? C_HEADER : C_PANEL);
    drawText(top,L"灯塔重启",C_HEADER,left+3);
    drawText(top+2,L"桥东的五个人平安过桥。",C_HUD,left+3);
    int seen=0;
    for (int i=0;i<Campaign::Rooms;++i) if (world.Visited(i)) ++seen;
    wchar_t line[80];
    std::swprintf(line,std::size(line),L"探索 %d/%d 区    碎片 %d",seen,Campaign::Rooms,world.shardCount);
    drawText(top+4,line,C_GEM,left+3);
    std::swprintf(line,std::size(line),L"游玩耗时 %ls（死亡 %d 次，罚时 +%lld 秒）",
                  FormatTime(world.playedTime,true).c_str(),world.deaths,
                  static_cast<long long>(world.PenaltyTime().count()));
    drawText(top+6,line,C_HUD,left+3);
    std::swprintf(line,std::size(line),L"综合总耗时 %ls",FormatTime(world.TotalTime(),true).c_str());
    drawText(top+7,line,C_EXIT,left+3);
    drawText(top+9,L"R 开始新旅程     Q 退出",C_MUTED,left+3);
}
}
int RunMicroLight(int argc, char** argv, const std::string& levelPath, const LevelData* preview) {
    char error[160]{};
    const auto parsed = DebugParseArgs(argc, argv, gDebug, error, sizeof(error));
    const DebugSettings& saved = DebugConsole::Settings();
    // 命令台是菜单里的临时对象；真正的设置在静态区保存，并在每次开局前并入游戏参数。
    gDebug.god = gDebug.god || saved.god;
    gDebug.boxes = gDebug.boxes || saved.boxes;
    gDebug.fps = gDebug.fps || saved.fps;
    gDebug.noclip = saved.noclip;
    gDebug.paused = saved.paused;
    gDebug.giveN = saved.giveKeys > 0 ? saved.giveKeys : gDebug.giveN;
    if (saved.tpX >= 0 && saved.tpY >= 0) {
        gDebug.tpX = saved.tpX;
        gDebug.tpY = saved.tpY;
    }
    gDebug.setHp = saved.setHp;
    gDebug.speedMul = std::clamp(saved.speedMul, 1, 8);
    if (saved.spawnX >= 0 && saved.spawnY >= 0) {
        gDebug.spawnX = saved.spawnX;
        gDebug.spawnY = saved.spawnY;
    }
    gDebug.killEnemies = saved.killEnemies;
    if (saved.roomWant >= 1 && saved.roomWant <= Campaign::Rooms)
        gDebug.room = saved.roomWant;
    if (parsed == DebugParse::Help) {
        DebugPrintUsage(argv[0]);
        std::cout << "  --menu                mode selection\n"
                     "  --play [--level FILE] play Micro Light\n"
                     "  --classic [FILE]      play the classic map\n"
                     "  --editor [FILE]       level editor\n"
                     "  --classic-editor [FILE] original editor for classic mode\n"
                     "  --check [FILE]        validate a map\n"
                     "  --debug               debug console\n";
        return 0;
    }
    if (parsed == DebugParse::Error) { std::cerr << error << '\n'; return 2; }
    LevelData editedLevel;
    const LevelData* selectedLevel = preview;
    if (!levelPath.empty()) {
        std::vector<LevelError> errors;
        if (!LevelLoader(LEVEL_W, LEVEL_H).Load(levelPath, editedLevel, errors)) {
            std::cerr << "关卡加载失败: " << levelPath << '\n' << FormatErrors(errors);
            return 1;
        }
        if (!errors.empty()) std::cerr << FormatErrors(errors);
        selectedLevel = &editedLevel;
    }
    const bool campaign = !selectedLevel && !gDebug.sandbox;
    Campaign::World travel;
    Campaign::World* world = campaign ? &travel : nullptr;
    if (world) {
        const int beginning = gDebug.room > 0 ? gDebug.room - 1 : 0;
        travel.Enter(beginning);
        travel.checkpoint = travel.Here().ToWorld(travel.Here().start);
        if (gDebug.allAbilities) travel.abilities = AllAbilities;
    }
    if (!world && !loadLevel(selectedLevel)) return 1;
    Campaign::WorldRows worldRows;
    const char* rows[Campaign::WorldHeight]{};
    TileMapView map{world ? Campaign::WorldWidth : gMapWidth,
                    world ? Campaign::WorldHeight : MAP_H,rows};
    Player player;
    PlayerSkills skills;
    Effects effects;
    float cameraX = 0, cameraY = 0, shake = 0, hurtFlash = 0;
    bool cameraChanged = true, overview = false;
    std::array<std::unique_ptr<Enemy>, WorldEnemies> owned;
    std::array<Enemy*, WorldEnemies> enemies{};
    Warden* boss = nullptr;
    bool won = false, showAtlas = false, interact = false;
    Campaign::StoryPanel story;
    const bool headless = gDebug.runFrames > 0;
    float noticeTime = 0;
    const wchar_t* notice = L"";
    auto say = [&](const wchar_t* text, float seconds = 5.5f) {
        notice = text; noticeTime = seconds;
    };
    float safeX = 0, safeY = 0;
    auto restart = [&](bool fromCommandLine = false) {
        if (world) {
            worldRows = Campaign::Terrain();
            world->ApplyCircuits(worldRows);
            loadWorld(*world);
            const int id = Campaign::RegionAt(static_cast<float>(gSpawnX),static_cast<float>(gSpawnY));
            if (id >= 0) world->Enter(id);
            for (int y = 0; y < map.h; ++y) rows[y] = worldRows[y].data();
        } else {
            if (!fromCommandLine) loadLevel(selectedLevel);
            for (int y = 0; y < map.h; ++y) rows[y] = gMap[y];
        }
        player.maxHp = world ? world->maxHp : PLAYER_HP;
        player.abilities = world ? world->abilities : AllAbilities;
        player.upgrades = world ? world->upgrades : 0;
        player.Reset(static_cast<float>(gSpawnX), gSpawnY + 1.0f - PLAYER_H);
        player.gems = gDebug.giveN + (world ? world->shardCount : 0);
        player.DebugGod(gDebug.god);
        player.DebugNoclip(gDebug.noclip);
        player.DebugSetHp(gDebug.setHp);
        skills = {};
        effects = {};
        cameraChanged = true;
        shake = hurtFlash = 0;
        if (fromCommandLine && gDebug.tpX >= 0) {
            Body target = player.body;
            const auto at = world ? world->Here().ToWorld({gDebug.tpX,gDebug.tpY}) :
                                   Campaign::Cell{gDebug.tpX,gDebug.tpY};
            target.x = static_cast<float>(at.x);
            target.y = static_cast<float>(at.y);
            if (!OverlapSolid(map, target.x, target.y, target.w, target.h))
                player.DebugSetPos(target.x, target.y);
        }
        safeX = player.body.x; safeY = player.body.y;
        boss = nullptr;
        for (auto& e : owned) e.reset();
        enemies.fill(nullptr);
        gExtraEnemyCount = 0;
        if (gDebug.spawnX >= 0 && gDebug.spawnY >= 0 && gEnemyCount < WorldEnemies) {
            gEnemies[gEnemyCount] = {'g', gDebug.spawnX, gDebug.spawnY, false};
            gExtraEnemyCount = 1;
        }
        for (int i = 0; i < ActiveEnemyCount(); ++i) {
            const auto& s = gEnemies[i];
            if (s.kind == 'f') owned[i] = std::make_unique<Flyer>(static_cast<float>(s.x), static_cast<float>(s.y));
            else if (s.kind == 's') owned[i] = std::make_unique<Shooter>(static_cast<float>(s.x), static_cast<float>(s.y));
            else if (s.kind == 'c') owned[i] = std::make_unique<Charger>(static_cast<float>(s.x), static_cast<float>(s.y));
            else if (s.kind == 'b') owned[i] = std::make_unique<Guard>(static_cast<float>(s.x), static_cast<float>(s.y));
            else if (s.kind == 'B') {
                auto core = std::make_unique<Warden>(static_cast<float>(s.x),s.y+1.0f);
                if (world && world->bossDown) core->hp = 0;
                boss = core.get();
                owned[i] = std::move(core);
            }
            else owned[i] = std::make_unique<Walker>(static_cast<float>(s.x), static_cast<float>(s.y));
            if (s.reinforced) owned[i]->Reinforce();
            if (gDebug.killEnemies) owned[i]->hp = 0;
            enemies[i] = owned[i].get();
        }
        won = false;
    };
    restart(true);
    if (world && !headless) story = Campaign::Chapter(world->region);
    std::unique_ptr<ConsoleSession> console;
    if (!headless) console = std::make_unique<ConsoleSession>();
    ConsoleKeyboard keyboard(!headless);
    if (console && !keyboard.Available()) {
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
    int speed = 2;
    auto openGm = [&] {
        GmPanel gm;
        gm.Toggle(L"无敌", gDebug.god);
        gm.Speed(speed);
        gm.Action(L"恢复生命", [&] {
            if (!player.Alive()) restart();
            player.hp = player.maxHp;
            hitstop = hurtFlash = 0;
        });
        int region = world ? world->region : 0;
        if (world) {
            gm.Action(L"解锁全部技能", [&] {
                world->abilities = player.abilities = AllAbilities;
            });
            gm.Choice(L"区域传送", [&] {
                return std::to_wstring(region+1) + L"  " + Campaign::Atlas()[region].name;
            }, [&](int dir) {
                region = (region + dir + Campaign::Rooms) % Campaign::Rooms;
            }, [&] {
                world->Enter(region);
                const auto destination = world->Here().ToWorld(world->Here().start);
                player.Reset(static_cast<float>(destination.x), destination.y + 1.0f - PLAYER_H);
                player.invuln = 1;
                safeX = player.body.x;
                safeY = player.body.y;
                cameraChanged = true;
                skills = {};
                effects = {};
                story = {};
                showAtlas = false;
                hitstop = hurtFlash = shake = noticeTime = 0;
            });
        }
        gm.Action(L"收集本区全部碎片", [&] {
            for (int i = 0; i < gGemCount; ++i) {
                auto& gem = gGems[i];
                if (gem.taken || (world && gem.region != world->region)) continue;
                if (world) world->TakeShard(gem.region, gem.index);
                gem.taken = true;
                ++player.gems;
                --gGemLeft;
            }
        });
        gm.Toggle(L"显示碰撞框", gDebug.boxes);
        gm.Toggle(L"显示帧率", gDebug.fps);
        gm.Toggle(L"显示坐标与速度", gDebug.diagnostics);
        gm.Action(world ? L"返回检查点" : L"重新开始", [&] {
            restart();
            hitstop = noticeTime = 0;
            showAtlas = false;
            story = {};
        });
        gm.Show(keyboard);
        player.DebugGod(gDebug.god);
        pending = {};
        interact = false;
        accumulator = 0;
        renderTime = 1.0 / 30.0;
        fps = {};
        last = std::chrono::steady_clock::now();
    };
    while (!headless || frames < gDebug.runFrames) {
        if (headless) accumulator += STEP;
        else {
            keyboard.Poll();
            if (!won && keyboard.Pressed(VK_F5)) {
                openGm();
                continue;
            }
            const auto now = std::chrono::steady_clock::now();
            if (world && !story.title && !showAtlas && !won && player.Alive())
                world->playedTime += now-last;
            const double elapsed = std::chrono::duration<double>(now-last).count();
            renderTime += elapsed;
            last = now;
            if (story.title) {
                accumulator = 0;
                if (keyboard.AnyPressed()) {
                    story = {};
                    keyboard.SuppressHeld();
                }
            } else if (gDebug.paused) {
                if (keyboard.Pressed('Q') || keyboard.Pressed(VK_ESCAPE)) break;
                accumulator = 0;
                pending = {};
            } else {
                if (keyboard.Pressed('Q') || keyboard.Pressed(VK_ESCAPE)) break;
                accumulator += std::min(0.25,elapsed) * gDebug.speedMul * speed / 2.0;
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
                interact |= world && keyboard.Pressed('E');
                if (world && keyboard.Pressed(VK_TAB)) {
                    showAtlas = !showAtlas; accumulator = 0; interact = false; pending = {};
                }
                if (showAtlas) accumulator = 0;
                if (keyboard.Pressed('R')) {
                    const bool newRun = won && world;
                    if (newRun) {
                        travel = Campaign::World{};
                        travel.Enter(Campaign::Hub);
                        travel.checkpoint = travel.Here().ToWorld(travel.Here().start);
                    }
                    restart(); hitstop = 0; pending = {}; interact = false; showAtlas = false;
                    if (newRun) story = Campaign::Chapter(Campaign::Hub);
                    else if (world) say(L"已回到检查点，探索进度保留。");
                }
                if (keyboard.Pressed('Z')) { overview = !overview; cameraChanged = true; }
                for (int i = 0; i < 4; ++i) {
                    if (keyboard.Pressed(VK_F1 + i)) DebugHotkey(VK_F1 + i, gDebug);
                }
            }
        }
        while (!story.title && accumulator + 1e-9 >= STEP) {
            accumulator -= STEP; ++frames;
            noticeTime = std::max(0.0f,noticeTime - STEP);
            effects.Update(STEP);
            shake = std::max(0.0f, shake - STEP);
            hurtFlash = std::max(0.0f, hurtFlash - STEP);
            if (hitstop > 0) { hitstop = std::max(0.0f, hitstop - STEP); continue; }
            player.DebugGod(gDebug.god);
            if (!won && player.Alive()) {
                const bool wasGrounded = player.body.onGround;
                const float oldVy = player.body.vy;
                player.Update(pending, map, STEP);
                if (world) {
                    const int id = Campaign::RegionAt(player.body.x + player.body.w/2,
                                                      player.body.y + player.body.h/2);
                    if (id >= 0 && id != world->region && world->Enter(id) && !headless) {
                        story = Campaign::Chapter(id);
                        pending = {};
                        interact = false;
                        accumulator = 0;
                        break;
                    }
                }
                const bool inArena = world && world->region == Campaign::Core;
                for (auto* enemy : std::span(enemies.data(),ActiveEnemyCount()))
                    if (enemy != boss || inArena)
                        enemy->Update(player,map,STEP);
                struct CircuitContact { Campaign::World* world; const wchar_t* label = nullptr; } contact{world};
                const auto boltSwitch = [](const Body& shot, void* state) {
                    auto& contact = *static_cast<CircuitContact*>(state);
                    if (const auto* label = contact.world->Bolt(shot)) {
                        contact.label = label;
                        return true;
                    }
                    return false;
                };
                const auto ranged = skills.Update(pending, player, map, enemies.data(), ActiveEnemyCount(), STEP,
                                                  world ? +boltSwitch : nullptr, &contact);
                if (world && skills.Pulsed())
                    if (const auto* label = world->Pulse(map,skills.PulseX(),skills.PulseY(),player.PulseRadius()))
                        contact.label = label;
                if (contact.label) {
                    world->ApplyCircuits(worldRows);
                    say(contact.label,7);
                }
                const bool blastHit = inArena && boss && boss->ApplyBlast(player,map);
                auto melee = Combat::Resolve(player, enemies.data(), ActiveEnemyCount(), map);
                if (blastHit) {
                    melee.playerHurt = true;
                    melee.hitstop = std::max(melee.hitstop,HITSTOP);
                }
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
                    if (inArena && boss && boss->BlastStarted()) {
                        shake = std::max(shake,0.16f);
                        for (const auto& zone : boss->BlastZones()) effects.Eruption(zone);
                    }
                    if (skills.Fired()) effects.Burst(cx, feet - 0.49f, C_BOLT, 8, '.');
                    if (skills.Pulsed()) effects.Burst(cx, feet - 0.7f, C_PULSE, 22, '*');
                    if (player.TookAirJump()) {
                        effects.Burst(cx,feet-0.2f,C_PLAYER,16,'+');
                        effects.Burst(cx,feet-0.4f,C_FLASH,6,'.');
                    }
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
                        if (world) {
                            world->TakeShard(gem.region,gem.index);
                            if (player.Alive() && world->shardCount % 6 == 0 && player.hp < player.maxHp) {
                                ++player.hp;
                                say(L"碎片修复了 1 点生命。",3);
                            }
                        }
                        if (!headless) effects.Burst(gem.x + 0.5f, gem.y + 0.5f, C_GEM, 8, '+');
                    }
                }
                if (world && player.Alive()) {
                    if (boss && !boss->Alive() && !world->bossDown) {
                        world->bossDown = true;
                        say(L"核心停止攻击。到右侧重启台按 E。");
                    }
                    if (!player.Dashing() && !gDebug.noclip && Campaign::TouchesTile(map,player.body,'~')) {
                        player.DebugSetPos(safeX,safeY);
                        say(L"气流把你推回了风口边。贴近再冲刺。",3);
                    }
                    if (!gDebug.noclip && Campaign::TouchesTile(map,player.body,'^')) player.Hurt(1,cx+0.1f);
                    else if (player.body.onGround && !player.Dashing() &&
                             !Campaign::TouchesTile(map,player.body,'~')) {
                        safeX = player.body.x; safeY = player.body.y;
                    }
                }
                if (!world) {
                    const int px = static_cast<int>(player.body.x + player.body.w / 2);
                    const int py = static_cast<int>(player.body.y + player.body.h - 0.01f);
                    won = map.at(px, py) == 'E';
                } else if (!player.Alive()) ++world->deaths;
                else {
                    const auto& room = world->Here();
                    const int pickup = world->NearbyPickup(player.body, interact);
                    if (pickup >= 0 && world->TakePickup(pickup)) {
                        const auto& item = room.pickups[pickup];
                        player.abilities = world->abilities;
                        player.upgrades = world->upgrades;
                        player.maxHp = world->maxHp;
                        player.hp = player.maxHp;
                        say(Campaign::PickupHint(item),7);
                        if (!headless) {
                            effects.Burst(cx,feet-0.7f,PickupColor(item),34,'+');
                            effects.Burst(cx,feet-0.8f,C_FLASH,12,'*');
                        }
                    } else if (interact) {
                        if (Campaign::NearFeet(player.body,Campaign::RestartTerminal)) {
                            if (world->bossDown) {
                                won = true;
                                if (!headless) story = Campaign::EndingStory();
                            }
                            else say(L"巡防尚未停止，重启台未就绪。");
                        } else if (Campaign::NearFeet(player.body,Campaign::BossCheckpoint)) {
                            world->checkpoint = Campaign::BossCheckpoint;
                            player.hp = player.maxHp;
                            if (boss) boss->Reset();
                            world->bossDown = false;
                            say(L"战前检查点已保存。生命已恢复，守灯核心已重置。");
                        } else if (room.station && Campaign::NearFeet(player.body,room.ToWorld(*room.station))) {
                            world->checkpoint = room.ToWorld(*room.station);
                            player.hp = player.maxHp;
                            say(L"维修终端已同步检查点，生命已恢复。");
                        } else if (Campaign::NearFeet(player.body,room.ToWorld(room.log))) {
                            if (!headless) story = {L"旧城记录",{room.journal}};
                        }
                        else if (noticeTime <= 0)
                            say(L"走近发光物品、维修站或记录再按 E。",2.5f);
                    }
                }
            }
            interact = false;
            pending.jumpPressed = pending.dashPressed = pending.attackPressed = false;
            pending.firePressed = pending.pulsePressed = false;
            if (story.title) pending = {};
        }
        if (headless) continue;
        if (renderTime < 1.0 / 30.0) { Sleep(1); continue; }
        renderTime = std::fmod(renderTime, 1.0 / 30.0);
        if (!console->Fit(overview, cameraChanged)) { Sleep(1); continue; }
        clearFB();
        const int sx = overview ? 2 : columns >= 104 ? 4 : 3;
        const int sy = overview ? 1 : 2;
        const int visibleHeight = hudStart() - 1;
        const int maxX = std::max(0, map.w * sx - columns);
        const int maxY = std::max(0, map.h * sy - visibleHeight);
        const auto& followed = player.body;
        const float targetX = std::clamp((followed.x + followed.w * 0.5f +
            followed.vx * 0.19f) * sx - columns * 0.44f, 0.0f, static_cast<float>(maxX));
        const float blend = cameraChanged ? 1.0f : 0.24f;
        if (!story.title || cameraChanged) cameraX += (targetX - cameraX) * blend;
        const float head = followed.y * sy;
        const float feet = (followed.y + followed.h) * sy;
        constexpr float margin = 2.0f;
        if (cameraChanged) cameraY = feet - visibleHeight * 0.75f;
        cameraY = std::clamp(cameraY, feet - (visibleHeight - margin), head - margin);
        cameraY = std::clamp(cameraY, 0.0f, static_cast<float>(maxY));
        cameraChanged = false;
        const int jolt = shake > 0 && followed.onGround ? (frames % 4 < 2 ? 1 : -1) : 0;
        const Viewport view{sx, sy, std::clamp(static_cast<int>(std::round(cameraX)) + jolt, 0, maxX),
                                    std::clamp(static_cast<int>(std::round(cameraY)), 0, maxY)};
        auto point = [&](float x, float y, wchar_t glyph, Color color) { view.Point(x, y, glyph, color); };
        DrawTerrain(view,map,world ? world->region : -1,frames);
        if (world) DrawLandmarks(*world,view,frames);
        const Warden* shownBoss = world && world->region == Campaign::Core ? boss : nullptr;
        if (shownBoss && shownBoss->Alive()) DrawBossAttack(*shownBoss,view,frames);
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
        for (int i = 0; i < ActiveEnemyCount(); ++i) {
            auto* enemy = enemies[i];
            if (!enemy->Alive()) continue;
            ++remaining;
            DrawEnemy(*enemy, view, frames);
            for (const auto& shot : enemy->Projectiles())
                drawBolt(shot,shot.attackOverride >= PLAYER_DEF+2 ? C_BLAST_FIRE : C_WARN);
        }
        for (const auto& shot : skills.Bolts()) drawBolt(shot, C_BOLT);
        if (skills.PulseRemaining() > 0) {
            const float radius = 0.5f + (player.PulseRadius()-0.5f) * (1 - skills.PulseRemaining() / PULSE_TIME);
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
            for (int i=0;i<ActiveEnemyCount();++i) {
                auto& enemy = *enemies[i];
                if (!enemy.Alive()) continue;
                outline(enemy.body);
                for (const auto& b : enemy.Projectiles()) if (b.active) outline(b.body);
            }
            for (const auto& b : skills.Bolts()) if (b.active) outline(b.body);
        }
        for (int x = 0; x < columns; ++x) put(x, 0, L' ', C_HEADER);
        wchar_t title[64];
        if (world) {
            std::swprintf(title,std::size(title),L"终端骑士  %02d/%02d  %ls",
                          world->region+1,Campaign::Rooms,world->Here().name);
            drawText(0,title,C_HEADER,2);
            if (shownBoss && shownBoss->Alive()) DrawBossBar(*shownBoss);
            else drawText(0,L"F5 GM    Z 远景",C_HEADER,columns-20);
        } else {
            drawText(0,L"终端骑士  练习关",C_HEADER,2);
            drawText(0,L"F5 GM  出口 >",C_HEADER,columns-14);
        }
        DebugFpsFrame(fps);
        wchar_t prompt[90]{};
        const bool canPickUp = world && player.Alive() && !won &&
                               world->NearbyPickup(player.body, true) >= 0;
        const bool atBossSave = world && player.Alive() && !won &&
                               Campaign::NearFeet(player.body,Campaign::BossCheckpoint);
        if (world && player.Alive() && !won && !canPickUp && !atBossSave && noticeTime <= 0) {
            const auto& room = world->Here();
            if (Campaign::NearFeet(player.body,Campaign::RestartTerminal))
                std::swprintf(prompt,std::size(prompt),L"E  重启灯塔");
            else if (room.station && Campaign::NearFeet(player.body,room.ToWorld(*room.station)))
                std::swprintf(prompt,std::size(prompt),L"E  维修终端：回复生命并设为检查点");
            else if (Campaign::NearFeet(player.body,room.ToWorld(room.log)))
                std::swprintf(prompt,std::size(prompt),L"E  阅读旧城记录");
        }
        const wchar_t* hudNotice = noticeTime > 0 ? notice : prompt;
        if (canPickUp) hudNotice = L"E  拾取发光物品";
        if (atBossSave && noticeTime <= 0) hudNotice = L"E  战前存档并重置守灯核心";
        if (gDebug.paused) hudNotice = L"调试暂停中：按 Q 退出";
        DrawHud(player,skills,remaining,won,fps,overview,world,shownBoss,hudNotice);
        if (story.title) DrawStory(story);
        else if (world && won) DrawEnding(*world);
        else if (world && showAtlas) DrawAtlas(*world);
        if (gDebug.diagnostics) {
            wchar_t line[96];
            const auto origin = world ? world->Here().origin : Campaign::Cell{};
            std::swprintf(line,std::size(line),L"F4 %d  x %.1f y %.1f  vx %.1f vy %.1f  HP %d  死亡 %d",
                          world ? world->region+1 : 0,player.body.x-origin.x,player.body.y-origin.y,
                          player.body.vx,player.body.vy,player.hp,world ? world->deaths : 0);
            drawText(1,line,C_HEADER,1);
        }
        flushFB(console->output, console->valid);
        Sleep(1);
    }
    if (headless) std::cout << "HEADLESS DONE frames=" << frames << " hp=" << player.hp
                            << " room=" << (world ? world->region+1 : 0)
                            << " abilities=" << static_cast<int>(player.abilities) << '\n';
    return 0;
}
