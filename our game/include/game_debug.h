#pragma once
// ---------------------------------------------------------------
// debug.h   D1 / D 负责
// 调试命令：-god / -tp / -give / -boxes / -fps
//
// 三条设计约束（以后改这个文件时不要破坏）：
//   1. 不 include <windows.h>，不认识 Game / Player / Body / TileMap。
//   2. 游戏把"状态"喂进来，这里只回"数据"。于是 debug.cpp 不依赖地图，
//      没有 Map.cpp 也能编译、能单测、能跑。
//   3. 运行时打印的字符串全部 ASCII - 控制台代码页 936 下中文会乱码。
// ---------------------------------------------------------------

#include <chrono>

struct DebugFlags {
    bool god = false;   // -god          无敌
    bool boxes = false;   // -boxes        画碰撞盒
    bool fps = false;   // -fps          显示帧率
    int  giveN = 0;       // -give [N]     给 N 把钥匙（省略 N 就是 1）
    int  tpX = -1;      // -tp X Y       传送到格坐标；-1 表示没指定
    int  tpY = -1;
    int  runFrames = 0;   // --frames N    跑 N 帧后退出（自动测试用）
    int  room = 0;        // --room selects a campaign region
    bool allAbilities = false, sandbox = false, diagnostics = false;
};

// 全组只读。只有 debug 模块解析参数、和 F1..F3 热键会写它。
extern DebugFlags gDebug;

enum class DebugParse { Ok, Help, Error };

// 解析 argv。Error 时 err 里放一句给人看的话（不带换行）。
// 进来先清空 out，所以失败不会留下"半截状态"。
DebugParse DebugParseArgs(int argc, char** argv, DebugFlags& out,
    char* err, int errCap);

void DebugPrintUsage(const char* exeName);
void DebugPrintState(const DebugFlags& f);

// -tp 的落地：从 (wantX,wantY) 起螺旋往外找一格能站的地方。
// 找不到（8 格内全是墙）返回 false，调用方保持原位。
typedef bool (*DebugBlockedFn)(int tileX, int tileY, void* user);
bool DebugFindFreeTile(DebugBlockedFn blocked, void* user,
    int mapW, int mapH,
    int wantX, int wantY,
    int& outX, int& outY);

// -boxes：只算、不画。给你一串屏幕格坐标，你自己 put()。
// 这样它能单测，也不依赖渲染层。
struct DebugRect { float x, y, w, h; };          // 世界坐标（tile 为单位）
struct DebugCell { int sx, sy; char ch; };      // 屏幕格坐标 + 字符

// 把 rect 的外框换算成屏幕格，裁剪到 [0,viewW) x [0,viewH)，
// 最多写 cap 个，返回实际写入数量。
int DebugRectOutline(const DebugRect& r, int camX, int viewW, int viewH,
    DebugCell* cells, int cap);

// -fps：0.5 秒一个统计窗口，窗口内不报数就沿用上一次的。
struct FpsCounter {
    std::chrono::steady_clock::time_point t0{};
    int   frames = 0;
    float fps = 0.f;
    float frameMs = 0.f;
};
void DebugFpsFrame(FpsCounter& c);
void DebugFpsText(const FpsCounter& c, char* buf, int cap);

// F1 帧率 / F2 碰撞盒 / F3 无敌。返回 true 表示这个键归我管。
bool DebugHotkey(int vk, DebugFlags& f);
