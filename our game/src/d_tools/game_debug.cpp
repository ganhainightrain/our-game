#include "game_debug.h"
#include "campaign.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

DebugFlags gDebug;

namespace {

    bool Is(const char* a, const char* b) { return std::strcmp(a, b) == 0; }

    // 严格整数：拒绝 "12abc"、""、溢出。范围外也算失败 —— 这样
    // "-tp 9999 3" 和 "-tp 12" 能报出两条不同的错。
    bool ParseInt(const char* s, int& out, int lo, int hi) {
        if (!s || !*s) return false;
        char* end = nullptr;
        long v = std::strtol(s, &end, 10);
        if (end == s || *end != '\0') return false;
        if (v < lo || v > hi) return false;
        out = static_cast<int>(v);
        return true;
    }

    DebugParse Fail(char* err, int cap, const char* msg, const char* arg) {
        if (err && cap > 0) {
            if (arg) std::snprintf(err, static_cast<size_t>(cap), msg, arg);
            else     std::snprintf(err, static_cast<size_t>(cap), "%s", msg);
        }
        return DebugParse::Error;
    }

} // namespace

DebugParse DebugParseArgs(int argc, char** argv, DebugFlags& out,
    char* err, int errCap) {
    // 先攒在本地，整条命令解析成功才交给调用方。这样中途报错时
    // out 仍是全关的默认值，不会有"半截配置"带进游戏。
    out = DebugFlags{};
    DebugFlags f;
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
            if (i + 1 >= argc || !ParseInt(argv[++i], f.room, 1, Campaign::Rooms))
                return Fail(err, errCap, "--room expects a room number 1..11", nullptr);
            continue;
        }

        if (Is(a, "-give")) {
            int n = 1;
            // 只有下一个 token 是数字才吃掉它，否则 "-give -god" 里的 -god 仍然生效
            if (i + 1 < argc && argv[i + 1] && argv[i + 1][0] != '-') {
                if (!ParseInt(argv[i + 1], n, 1, 999))
                    return Fail(err, errCap, "-give needs a count 1..999, got '%s'", argv[i + 1]);
                ++i;
            }
            f.giveN = n;
            continue;
        }

        if (Is(a, "-tp")) {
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

        return Fail(err, errCap, "unknown argument '%s' (try -h)", a);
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

void DebugPrintState(const DebugFlags& f) {
    char tp[24];
    if (f.tpX >= 0) std::snprintf(tp, sizeof(tp), "(%d,%d)", f.tpX, f.tpY);
    else            std::snprintf(tp, sizeof(tp), "-");
    std::printf("[DEBUG] god=%s  boxes=%s  fps=%s  give=%d  tp=%s  frames=%d\n",
        f.god ? "on" : "off", f.boxes ? "on" : "off", f.fps ? "on" : "off",
        f.giveN, tp, f.runFrames);
}

bool DebugFindFreeTile(DebugBlockedFn blocked, void* user,
    int mapW, int mapH,
    int wantX, int wantY,
    int& outX, int& outY) {
    if (!blocked || mapW <= 0 || mapH <= 0) return false;

    if (wantX < 0) wantX = 0;
    if (wantY < 0) wantY = 0;
    if (wantX > mapW - 1) wantX = mapW - 1;
    if (wantY > mapH - 1) wantY = mapH - 1;

    auto freeAt = [&](int x, int y) -> bool {
        if (x < 0 || y < 0 || x >= mapW || y >= mapH) return false;
        return !blocked(x, y, user);
        };

    if (freeAt(wantX, wantY)) { outX = wantX; outY = wantY; return true; }

    const int kMaxRing = 8;
    for (int r = 1; r <= kMaxRing; ++r) {
        for (int dy = -r; dy <= r; ++dy) {
            for (int dx = -r; dx <= r; ++dx) {
                // 只走这一圈的边缘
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
    case 0x70: f.fps = !f.fps;   return true;   // F1
    case 0x71: f.boxes = !f.boxes; return true;   // F2
    case 0x72: f.god = !f.god;   return true;   // F3
    case 0x73: f.diagnostics = !f.diagnostics; return true; // F4
    default:   return false;
    }
}
