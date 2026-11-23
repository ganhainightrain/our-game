// gane\tests\debug_demo.cpp
// 占位宿主：仓库里一时没有 main.cpp / Map.cpp（被重构删掉了）时，
// 用它证明"调试命令是真的能跑"，而不是只有一堆没人调用的函数。
//
// 它自带一张 20x8 的假地图，只为了让 -tp / -boxes / -fps 有东西可作用。
// 真 main.cpp 一到，删掉本文件即可：debug.h / debug.cpp 一行都不用改。
//
// 编法：test.bat demo
// 试跑：build\tests\demo.exe --frames 30 -fps -boxes -god -give 2 -tp 3 2

#include "debug.h"

#include <chrono>
#include <conio.h>
#include <cstdio>
#include <cstring>
#include <thread>

static const int MAP_W = 20;
static const int MAP_H = 8;

static const char* kRows[MAP_H] = {
    "####################",
    "#..................#",
    "#..####............#",
    "#..#..#.......###..#",
    "#..#..#............#",
    "#..####............#",
    "#..................#",
    "####################",
};

static FpsCounter gFps;

static bool IsWall(int x, int y, void* /*user*/) {
    if (x < 0 || y < 0 || x >= MAP_W || y >= MAP_H) return true;
    return kRows[y][x] == '#';
}

static void DrawFrame(float px, float py, int frame) {
    char g[MAP_H][MAP_W + 1];
    for (int y = 0; y < MAP_H; ++y) {
        for (int x = 0; x < MAP_W; ++x) g[y][x] = kRows[y][x];
        g[y][MAP_W] = '\0';
    }

    // 先画碰撞盒，再画玩家：盒子是 1x2 的框，后画会把 @ 完全盖掉，
    // 这在真游戏里就是"开了 -boxes 以后找不到自己"的经典事故。
    if (gDebug.boxes) {
        DebugCell cells[64];
        const DebugRect box{ px, py, 1.0f, 2.0f };
        const int n = DebugRectOutline(box, 0, MAP_W, MAP_H, cells, 64);
        for (int i = 0; i < n; ++i) {
            if (cells[i].sy >= 0 && cells[i].sy < MAP_H &&
                cells[i].sx >= 0 && cells[i].sx < MAP_W)
                g[cells[i].sy][cells[i].sx] = cells[i].ch;
        }
    }

    const int playerX = static_cast<int>(px);
    const int playerY = static_cast<int>(py);
    if (playerY >= 0 && playerY < MAP_H && playerX >= 0 && playerX < MAP_W)
        g[playerY][playerX] = '@';

    std::printf("\x1b[H");   // 光标回左上角，整帧重画
    for (int y = 0; y < MAP_H; ++y) std::printf("%s\n", g[y]);

    if (gDebug.fps) {
        char line[64];
        DebugFpsText(gFps, line, sizeof line);
        std::printf("%-24s", line);
    }
    std::printf("GOD %s  KEYS %d  FRAME %d   [q quit | f fps | b boxes | g god]\n",
                gDebug.god ? "on " : "off", gDebug.giveN, frame);
    std::fflush(stdout);
}

int main(int argc, char** argv) {
    char err[192] = { 0 };
    const DebugParse parsed = DebugParseArgs(argc, argv, gDebug, err, sizeof err);
    if (parsed == DebugParse::Help) {
        DebugPrintUsage(argv[0]);
        return 0;
    }
    if (parsed == DebugParse::Error) {
        std::fprintf(stderr, "[DEBUG] %s\n", err);
        DebugPrintUsage(argv[0]);
        return 2;
    }

    std::printf("[demo] stand-in host: no Map.cpp yet, this is a 20x8 fake room\n");
    DebugPrintState(gDebug);

    float px = 2.5f;
    float py = 6.5f;
    if (gDebug.tpX >= 0) {
        int fx = 0, fy = 0;
        if (DebugFindFreeTile(IsWall, nullptr, MAP_W, MAP_H, gDebug.tpX, gDebug.tpY, fx, fy)) {
            px = static_cast<float>(fx) + 0.5f;
            py = static_cast<float>(fy) + 0.5f;
            if (fx != gDebug.tpX || fy != gDebug.tpY)
                std::printf("[DEBUG] -tp (%d,%d) is solid, snapped to (%d,%d)\n",
                            gDebug.tpX, gDebug.tpY, fx, fy);
        } else {
            std::printf("[DEBUG] -tp (%d,%d) has no free tile nearby, keeping spawn\n",
                        gDebug.tpX, gDebug.tpY);
        }
    }

    const int limit = gDebug.runFrames;
    int frame = 0;
    for (;;) {
        if (limit > 0 && frame >= limit) break;

        if (_kbhit()) {
            const int ch = _getch();
            if (ch == 'q' || ch == 'Q') break;
            if (ch == 'f') DebugHotkey(0x70, gDebug);
            if (ch == 'b') DebugHotkey(0x71, gDebug);
            if (ch == 'g') DebugHotkey(0x72, gDebug);
        }

        DrawFrame(px, py, frame);
        DebugFpsFrame(gFps);
        ++frame;

        if (limit > 0) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        else           std::this_thread::sleep_for(std::chrono::milliseconds(33));
    }

    std::printf("\n[demo] exited after %d frames\n", frame);
    return 0;
}
