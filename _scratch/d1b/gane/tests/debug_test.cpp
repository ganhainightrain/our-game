// gane\tests\debug_test.cpp
// D1 验收第 2 条：这个小程序要能跑出预期输出。
// 编法（仓库根目录）：test.bat debug
//
// 为什么不用 assert：
//   assert 在 Release（/DNDEBUG）里整行被裁掉，测试会"假通过"；
//   而且 assert 一失败就 abort，跑不到后面的用例、也数不出条数。
//   所以这里用 CHECK 宏：只记录失败、继续跑、最后统一汇报。

#include "debug.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int gChecks = 0;
static int gFailed = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        ++gChecks;                                                           \
        if (!(cond)) {                                                       \
            ++gFailed;                                                       \
            std::printf("  FAIL line %d: %s\n", __LINE__, #cond);            \
        }                                                                    \
    } while (0)

// ---------------------------------------------------------------- argv
// 把一行字符串拆成 argv 数组，这样测的是"用户真的会敲的那条命令"，
// 而不是绕过解析直接改 struct。
struct Args {
    char  buf[256];
    char* v[16];
    int   n;
};

Args MakeArgs(const char* line) {
    Args a{};
    std::snprintf(a.buf, sizeof(a.buf), "%s", line);
    char* p = a.buf;
    a.v[a.n++] = (char*)"game.exe";
    while (*p && a.n < 16) {
        while (*p == ' ') ++p;
        if (!*p) break;
        a.v[a.n++] = p;
        while (*p && *p != ' ') ++p;
        if (*p) *p++ = '\0';
    }
    return a;
}

static DebugParse Parse(const char* line, DebugFlags& f, char* err, int cap) {
    Args a = MakeArgs(line);
    return DebugParseArgs(a.n, a.v, f, err, cap);
}

static void TestDefaults() {
    std::printf("[case] defaults\n");
    DebugFlags f;
    char err[128];
    CHECK(Parse("", f, err, sizeof err) == DebugParse::Ok);
    CHECK(!f.god && !f.boxes && !f.fps);
    CHECK(f.giveN == 0 && f.tpX == -1 && f.tpY == -1 && f.runFrames == 0);
}

static void TestToggles() {
    std::printf("[case] -god -boxes -fps\n");
    DebugFlags f;
    char err[128];
    CHECK(Parse("-god -boxes -fps", f, err, sizeof err) == DebugParse::Ok);
    CHECK(f.god && f.boxes && f.fps);
}

static void TestGive() {
    std::printf("[case] -give\n");
    DebugFlags f;
    char err[128];

    CHECK(Parse("-give 3", f, err, sizeof err) == DebugParse::Ok);
    CHECK(f.giveN == 3);

    CHECK(Parse("-give", f, err, sizeof err) == DebugParse::Ok);
    CHECK(f.giveN == 1);   // 省略数量 = 1 把

    // 关键用例：-give 后面跟的是开关，不能把它当数量吃掉
    CHECK(Parse("-give -god", f, err, sizeof err) == DebugParse::Ok);
    CHECK(f.giveN == 1 && f.god);

    CHECK(Parse("-give 0", f, err, sizeof err) == DebugParse::Error);
    CHECK(Parse("-give x", f, err, sizeof err) == DebugParse::Error);
}

static void TestTeleport() {
    std::printf("[case] -tp\n");
    DebugFlags f;
    char err[128];

    CHECK(Parse("-tp 12 8", f, err, sizeof err) == DebugParse::Ok);
    CHECK(f.tpX == 12 && f.tpY == 8);

    // 少一个参数的报错必须和越界报错不一样，否则用户没法猜
    CHECK(Parse("-tp 12", f, err, sizeof err) == DebugParse::Error);
    CHECK(std::strstr(err, "two tile coords") != nullptr);

    CHECK(Parse("-tp 9999 3", f, err, sizeof err) == DebugParse::Error);
    CHECK(std::strstr(err, "0..4095") != nullptr);

    CHECK(Parse("-tp 1 y", f, err, sizeof err) == DebugParse::Error);
}

static void TestFramesAndBadArgs() {
    std::printf("[case] --frames / bad args / help\n");
    DebugFlags f;
    char err[128];

    CHECK(Parse("--frames 90 -fps", f, err, sizeof err) == DebugParse::Ok);
    CHECK(f.runFrames == 90 && f.fps);

    CHECK(Parse("--frames", f, err, sizeof err) == DebugParse::Error);
    CHECK(Parse("--frames 0", f, err, sizeof err) == DebugParse::Error);

    // 未知参数要回显它自己，不然用户不知道是哪个词错了
    CHECK(Parse("--nope", f, err, sizeof err) == DebugParse::Error);
    CHECK(std::strstr(err, "--nope") != nullptr);

    CHECK(Parse("-h", f, err, sizeof err) == DebugParse::Help);
    CHECK(Parse("--help", f, err, sizeof err) == DebugParse::Help);
}

static void TestNoHalfState() {
    std::printf("[case] error resets flags\n");
    DebugFlags f;
    char err[128];
    // 先成功把状态改脏，再让它失败：失败后的状态必须是"干净"的，
    // 否则调用方会带着半截配置进游戏，这类 bug 极难查。
    CHECK(Parse("-god -give 5 -tp 3 4", f, err, sizeof err) == DebugParse::Ok);
    CHECK(f.god && f.giveN == 5);
    CHECK(Parse("-god --nope", f, err, sizeof err) == DebugParse::Error);
    CHECK(!f.god && f.giveN == 0 && f.tpX == -1);
}

// ---------------------------------------------------------------- 地图
struct FakeMap {
    const char* rows[16];
    int w, h;
};

static bool Blocked(int x, int y, void* user) {
    const FakeMap* m = static_cast<const FakeMap*>(user);
    if (x < 0 || y < 0 || x >= m->w || y >= m->h) return true;
    return m->rows[y][x] == '#';
}

static void TestFindFreeTile() {
    std::printf("[case] DebugFindFreeTile\n");
    FakeMap map = { { "########",
                      "#......#",
                      "#..##..#",
                      "#..##..#",
                      "#......#",
                      "########" }, 8, 6 };

    int x = -1, y = -1;
    // 空地：原地
    CHECK(DebugFindFreeTile(Blocked, &map, map.w, map.h, 1, 1, x, y));
    CHECK(x == 1 && y == 1);

    // 墙里：挪到旁边（1..3 之内，且不是墙）
    CHECK(DebugFindFreeTile(Blocked, &map, map.w, map.h, 3, 2, x, y));
    CHECK(!(x == 3 && y == 2));
    CHECK(!Blocked(x, y, &map));

    // 越界请求：夹回边界再找
    CHECK(DebugFindFreeTile(Blocked, &map, map.w, map.h, 999, 999, x, y));
    CHECK(x >= 0 && x < map.w && y >= 0 && y < map.h);

    // 全墙：放弃，返回值必须是 false
    FakeMap solid = { { "###", "###", "###" }, 3, 3 };
    CHECK(!DebugFindFreeTile(Blocked, &solid, solid.w, solid.h, 1, 1, x, y));
}

// ---------------------------------------------------------------- 画框
static void TestRectOutline() {
    std::printf("[case] DebugRectOutline\n");
    DebugCell cells[64];

    // 玩家 1x2 的盒子：占两格，两个角
    int n = DebugRectOutline({ 12.f, 8.f, 0.8f, 1.8f }, 0, 40, 20, cells, 64);
    CHECK(n == 2);
    CHECK(cells[0].sx == 12 && cells[0].sy == 8);
    CHECK(cells[1].sx == 12 && cells[1].sy == 9);

    // 2x2 的方块：外框 4 个角
    n = DebugRectOutline({ 1.f, 1.f, 2.f, 2.f }, 0, 40, 20, cells, 64);
    CHECK(n == 4);

    // 宽 3 高 2：上下两条边
    n = DebugRectOutline({ 0.f, 0.f, 3.f, 2.f }, 0, 40, 20, cells, 64);
    CHECK(n == 6);

    // 相机裁剪：盒子整体在相机左边
    n = DebugRectOutline({ 2.f, 2.f, 1.f, 1.f }, 10, 40, 20, cells, 64);
    CHECK(n == 0);

    // 相机裁剪：只露一半
    n = DebugRectOutline({ 9.f, 2.f, 3.f, 1.f }, 10, 40, 20, cells, 64);
    CHECK(n > 0);
    for (int i = 0; i < n; ++i) CHECK(cells[i].sx >= 0);

    // cap 截断：不能写溢出
    n = DebugRectOutline({ 0.f, 0.f, 10.f, 10.f }, 0, 40, 20, cells, 5);
    CHECK(n == 5);
}

// ---------------------------------------------------------------- 帧率
static void TestFps() {
    std::printf("[case] FpsCounter\n");
    using clock = std::chrono::steady_clock;

    // 第一次调用不该报数（窗口还没满），否则 HUD 一开始会出现 0.0 闪一下
    FpsCounter c;
    DebugFpsFrame(c);
    CHECK(c.fps == 0.f);

    // 假装窗口已经过了 0.5 秒、跑了 10 帧 => 20fps、每帧 50ms
    c = FpsCounter{};
    c.t0 = clock::now() - std::chrono::milliseconds(500);
    c.frames = 9;   // 再加下面这一帧 = 10
    DebugFpsFrame(c);
    CHECK(c.fps > 15.f && c.fps < 25.f);
    CHECK(c.frameMs > 40.f && c.frameMs < 60.f);

    char buf[64];
    DebugFpsText(c, buf, sizeof buf);
    CHECK(std::strstr(buf, "FPS") != nullptr);
}

static void TestHotkey() {
    std::printf("[case] DebugHotkey\n");
    DebugFlags f;
    CHECK(DebugHotkey(0x70, f));
    CHECK(f.fps);
    CHECK(DebugHotkey(0x70, f));
    CHECK(!f.fps);
    CHECK(DebugHotkey(0x71, f) && f.boxes);
    CHECK(DebugHotkey(0x72, f) && f.god);
    CHECK(!DebugHotkey('a', f));   // 别人的键，不许抢
}

int main() {
    std::printf("debug_test: debug.cpp unit tests\n");

    TestDefaults();
    TestToggles();
    TestGive();
    TestTeleport();
    TestFramesAndBadArgs();
    TestNoHalfState();
    TestFindFreeTile();
    TestRectOutline();
    TestFps();
    TestHotkey();

    std::printf("\n%d cases, %d checks, %d failed\n", 10, gChecks, gFailed);
    if (gFailed) {
        std::printf("RESULT: FAILED\n");
        return 1;
    }
    std::printf("RESULT: all passed\n");
    return 0;
}
