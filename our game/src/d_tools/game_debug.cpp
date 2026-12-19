// 由王梓秋完成。
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include "game_console.h"
#include "game_debug.h"
#include "campaign.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

DebugFlags gDebug;

namespace {

    bool Is(const char* a, const char* b) { return std::strcmp(a, b) == 0; }//ab相等？
    //only 123 not123ab ab123
    bool ParseInt(const char* s, int& out, int lo, int hi) {
        if (!s || !*s) return false;//空字符返回
        char* end = nullptr;
        long v = std::strtol(s, &end, 10);//转化为10进制，end是结束位置的指针
        if (end == s || *end != '\0') return false;//刚开始就结束
        if (v < lo || v > hi) return false;
        out = static_cast<int>(v);
        return true;
    }

    DebugParse Fail(char* err, int cap, const char* msg, const char* arg)/*写错误信息 + 返回错误码*/ {
        if (err && cap > 0) {
            if (arg) std::snprintf(err, static_cast<size_t>(cap), msg, arg);
            else     std::snprintf(err, static_cast<size_t>(cap), "%s", msg);
        }
        return DebugParse::Error;
    }

}

DebugParse DebugParseArgs(int argc, char** argv, DebugFlags& out,
    char* err, int errCap) {
    out = DebugFlags{};//初始化
    DebugFlags f;//局部变量
    if (err && errCap > 0) err[0] = '\0';

    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        if (!a || !*a) continue;

        if (Is(a, "-h") || Is(a, "--help") || Is(a, "-help") || Is(a, "/?"))
            return DebugParse::Help;

        if (Is(a, "-god")) { f.god = true; continue; }
        if (Is(a, "-boxes")) { f.boxes = true; continue; }
        if (Is(a, "-fps")) { f.fps = true; continue; }
        if (Is(a, "--all-abilities")) { f.allAbilities = true; continue; }
        if (Is(a, "--sandbox")) { f.sandbox = true; continue; }
        if (Is(a, "--room")) {
            if (i + 1 >= argc || !ParseInt(argv[++i], f.room, 1, Campaign::Rooms))//防止短路！
                return Fail(err, errCap, "--room expects a room number 1..11", nullptr);
            continue;
        }

        if (Is(a, "-give")) {
            int n = 1;
            if (i + 1 < argc && argv[i + 1]/*下一个参数非空*/ && argv[i + 1][0] != '-'/*下一个参数不是接下一个命令*/) {
                if (!ParseInt(argv[i + 1], n, 1, 999))
                    return Fail(err, errCap, "-give needs a count 1..999, got '%s'", argv[i + 1]);
                ++i;
            }
            f.giveN = n;
            continue;
        }

        if (Is(a, "-tp"))/*同上*/ {
            int x = 0, y = 0;
            if (i + 2 >= argc)
                return Fail(err, errCap, "-tp needs two tile coords: -tp X Y", nullptr);
            if (!ParseInt(argv[i + 1], x, 0, 4095))
                return Fail(err, errCap, "-tp X must be a tile number 0..4095, got '%s'", argv[i + 1]);
            if (!ParseInt(argv[i + 2], y, 0, 4095))
                return Fail(err, errCap, "-tp Y must be a tile number 0..4095, got '%s'", argv[i + 2]);
            f.tpX = x;
            f.tpY = y;
            i += 2;
            continue;
        }

        if (Is(a, "--frames")) {
            int n = 0;
            if (i + 1 >= argc)
                return Fail(err, errCap, "--frames N: missing count", nullptr);
            if (!ParseInt(argv[i + 1], n, 1, 1000000))
                return Fail(err, errCap, "--frames N: bad count '%s'", argv[i + 1]);
            f.runFrames = n;
            ++i;
            continue;
        }

        return Fail(err, errCap, "unknown argument '%s' (try -h)", a);//错误信息？
    }
    out = f;
    return DebugParse::Ok;
}

void DebugPrintUsage(const char* exeName) {
    std::printf("Usage: %s [options]\n", exeName ? exeName : "game.exe");
    std::printf("  -god            no damage (survival testing)\n");
    std::printf("  -boxes          draw collision boxes\n");
    std::printf("  -fps            show frame rate\n");
    std::printf("  -give [N]       give N keys (default 1)\n");
    std::printf("  -tp X Y         teleport to tile X,Y (snaps to nearby free tile)\n");
    std::printf("  --frames N      run N frames then quit (automated check)\n");
    std::printf("  --room 1..%-4d  debug start in a campaign region\n", Campaign::Rooms);
    std::printf("  --all-abilities unlock campaign abilities for debugging\n");
    std::printf("  --sandbox       launch the original single-map practice mode\n");
    std::printf("  -h, --help      show this help\n");
    std::printf("\nKeys: F1 fps   F2 boxes   F3 god\n");
    std::printf("Example: %s --frames 600 -fps -boxes > shot.txt\n", exeName ? exeName : "game.exe");
}

void DebugPrintState(const DebugFlags& f) {//打印状态
    char tp[24];
    if (f.tpX >= 0) std::snprintf(tp, sizeof(tp), "(%d,%d)", f.tpX, f.tpY);
    else            std::snprintf(tp, sizeof(tp), "-");
    std::printf("[DEBUG] god=%s  boxes=%s  fps=%s  give=%d  tp=%s  frames=%d\n",
        f.god ? "on" : "off", f.boxes ? "on" : "off", f.fps ? "on" : "off",
        f.giveN, tp, f.runFrames);
}

bool DebugFindFreeTile(DebugBlockedFn blocked, void* user,//传送到想要的位置，并且防止卡位
    int mapW, int mapH,
    int wantX, int wantY,
    int& outX, int& outY) {
    //检查参数
    if (!blocked || mapW <= 0 || mapH <= 0) return false;
    //检查想要的位置是否合法
    if (wantX < 0) wantX = 0;
    if (wantY < 0) wantY = 0;
    if (wantX > mapW - 1) wantX = mapW - 1;
    if (wantY > mapH - 1) wantY = mapH - 1;
    //freeAt：判断某格是否空着
    auto freeAt = [&](int x, int y) -> bool {
        if (x < 0 || y < 0 || x >= mapW || y >= mapH) return false;
        return !blocked(x, y, user);
        };

    if (freeAt(wantX, wantY)) { outX = wantX; outY = wantY; return true; }

    const int kMaxRing = 8;//绕8圈一圈一圈找能不能站
    for (int r = 1; r <= kMaxRing; ++r) {
        for (int dy = -r; dy <= r; ++dy) {
            for (int dx = -r; dx <= r; ++dx) {
                if (dx != -r && dx != r && dy != -r && dy != r) continue;
                if (freeAt(wantX + dx, wantY + dy)) {
                    outX = wantX + dx;
                    outY = wantY + dy;
                    return true;
                }
            }
        }
    }
    return false;
}
//以下AI
int DebugRectOutline(const DebugRect& r, int camX, int viewW, int viewH,
    DebugCell* cells, int cap) {
    if (!cells || cap <= 0 || viewW <= 0 || viewH <= 0) return 0;

    const int left = static_cast<int>(std::floor(r.x - static_cast<float>(camX)));
    const int right = static_cast<int>(std::ceil(r.x - static_cast<float>(camX) + r.w)) - 1;
    const int top = static_cast<int>(std::floor(r.y));
    const int bottom = static_cast<int>(std::ceil(r.y + r.h)) - 1;

    int n = 0;
    auto put = [&](int sx, int sy, char ch) {
        if (n >= cap) return;
        if (sx < 0 || sy < 0 || sx >= viewW || sy >= viewH) return;
        cells[n].sx = sx;
        cells[n].sy = sy;
        cells[n].ch = ch;
        ++n;
        };

    for (int x = left; x <= right; ++x) {
        const char ch = (x == left || x == right) ? '+' : '-';
        put(x, top, ch);
        if (bottom != top) put(x, bottom, ch);
    }
    for (int y = top + 1; y <= bottom - 1; ++y) {
        put(left, y, '|');
        if (right != left) put(right, y, '|');
    }
    return n;
}

void DebugFpsFrame(FpsCounter& c) {
    if (c.t0 == std::chrono::steady_clock::time_point{})
        c.t0 = std::chrono::steady_clock::now();

    ++c.frames;
    const auto now = std::chrono::steady_clock::now();
    const double dt = std::chrono::duration<double>(now - c.t0).count();
    if (dt < 0.5 || c.frames <= 0) return;

    c.fps = static_cast<float>(c.frames / dt);
    c.frameMs = static_cast<float>(dt * 1000.0 / c.frames);
    c.frames = 0;
    c.t0 = now;
}

void DebugFpsText(const FpsCounter& c, char* buf, int cap) {
    if (!buf || cap <= 0) return;
    std::snprintf(buf, static_cast<size_t>(cap), "FPS %.1f  %.1fms", c.fps, c.frameMs);
}

bool DebugHotkey(int vk, DebugFlags& f) {
    switch (vk) {
    case 0x70: f.fps = !f.fps;   return true;
    case 0x71: f.boxes = !f.boxes; return true;
    case 0x72: f.god = !f.god;   return true;
    case 0x73: f.diagnostics = !f.diagnostics; return true;
    default:   return false;
    }
}

void GmPanel::Toggle(const wchar_t* name, bool& value) {
    items.push_back({name, [&value] { return value ? L"已开启" : L"已关闭"; },
                     [&value](int) { value = !value; }, [&value] { value = !value; }});
}

void GmPanel::Speed(int& rate) {
    // 以半速为单位，1、2、4 分别对应半速、正常、双倍。
    auto adjust = [&rate](int step) {
        rate = step > 0 ? (rate == 4 ? 1 : rate * 2) : (rate == 1 ? 4 : rate / 2);
    };
    Choice(L"游戏速度", [&rate] { return rate == 1 ? L"0.5x" : rate == 2 ? L"1.0x" : L"2.0x"; },
           adjust, [adjust] { adjust(1); });
}

void GmPanel::Action(const wchar_t* name, std::function<void()> apply) {
    items.push_back({name, [] { return L"Enter 执行"; }, {}, apply});
}

void GmPanel::Choice(const wchar_t* name, std::function<std::wstring()> value,
                     std::function<void(int)> change, std::function<void()> apply) {
    items.push_back({name, value, change, apply});
}

void GmPanel::Show(ConsoleKeyboard& keys) {
    using namespace std;
    const HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    const int count = static_cast<int>(items.size());
    if (!count) return;
    int selected = 0, oldWidth = 0, oldHeight = 0;
    bool redraw = true;
    wstring feedback;
    keys.SuppressHeld();
    for (;;) {
        keys.Poll();
        if (keys.Pressed(VK_F5) || keys.Pressed(VK_ESCAPE)) break;
        const int nav = int(keys.Pressed(VK_DOWN) || keys.Pressed('S'))
                      - int(keys.Pressed(VK_UP) || keys.Pressed('W'));
        const int step = int(keys.Pressed(VK_RIGHT) || keys.Pressed('D'))
                       - int(keys.Pressed(VK_LEFT) || keys.Pressed('A'));
        if (nav) {
            selected = (selected + nav + count) % count;
            feedback.clear();
            redraw = true;
        }
        auto& row = items[selected];
        if (step && row.change) {
            row.change(step);
            feedback.clear();
            redraw = true;
        } else if (keys.Pressed(VK_RETURN) || keys.Pressed(VK_SPACE)) {
            row.apply();
            feedback = L"已应用  " + row.name;
            redraw = true;
        }
        CONSOLE_SCREEN_BUFFER_INFO info{};
        if (!GetConsoleScreenBufferInfo(out, &info)) break;
        const int width = info.srWindow.Right - info.srWindow.Left + 1;
        const int height = info.srWindow.Bottom - info.srWindow.Top + 1;
        if (redraw || width != oldWidth || height != oldHeight) {
            oldWidth = width;
            oldHeight = height;
            redraw = false;
            const int left = max(1, (width - 60) / 2 + 1);
            const int top = max(1, (height - count - 6) / 2 + 1);
            wstring text;
            auto at = [&](int x, int y) {
                text += L"\x1b[" + to_wstring(top + y) + L";" + to_wstring(left + x) + L"H";
            };
            auto line = [&](int y, const wchar_t* color, const wstring& label) {
                at(0, y);
                text += color;
                text.append(60, L' ');
                at(2, y);
                text += label;
            };
            const auto base = L"\x1b[0;38;5;252;48;5;235m";
            const auto accent = L"\x1b[0;38;5;121;48;5;235m";
            line(0, L"\x1b[0;1;38;5;159;48;5;24m", L"GM 控制台                                  已暂停");
            line(1, base, L"上下选择    左右调整    Enter 确认");
            for (int i = 0; i < count; ++i) {
                line(i+2, i == selected ? L"\x1b[0;1;38;5;232;48;5;117m" : base,
                     (i == selected ? L"> " : L"  ") + items[i].name);
                at(30, i+2);
                text += items[i].value();
            }
            line(count+2, accent, feedback);
            line(count+3, base, L"F5 / Esc  返回游戏");
            text += L"\x1b[0m";
            DWORD written = 0;
            WriteConsoleW(out, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
        }
        Sleep(10);
    }
    keys.SuppressHeld();
    DWORD written = 0;
    constexpr wchar_t clear[] = L"\x1b[0m\x1b[2J\x1b[H";
    WriteConsoleW(out, clear, static_cast<DWORD>(std::size(clear)-1), &written, nullptr);
}
