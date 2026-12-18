// 由王梓秋完成。
#pragma once

#include <chrono>

struct DebugFlags {
    bool god = false;
    bool boxes = false;
    bool fps = false;
    bool noclip = false;
    bool paused = false;
    int  giveN = 0;
    int  tpX = -1;
    int  tpY = -1;
    int  setHp = -1;
    int  speedMul = 1;
    int  spawnX = -1;
    int  spawnY = -1;
    bool killEnemies = false;
    int  runFrames = 0;
    int  room = 0;
    bool allAbilities = false, sandbox = false, diagnostics = false;
};

extern DebugFlags gDebug;

enum class DebugParse { Ok, Help, Error };

DebugParse DebugParseArgs(int argc, char** argv, DebugFlags& out,
    char* err, int errCap);

void DebugPrintUsage(const char* exeName);
void DebugPrintState(const DebugFlags& f);

typedef bool (*DebugBlockedFn)(int tileX, int tileY, void* user);
bool DebugFindFreeTile(DebugBlockedFn blocked, void* user,
    int mapW, int mapH,
    int wantX, int wantY,
    int& outX, int& outY);

struct DebugRect { float x, y, w, h; };
struct DebugCell { int sx, sy; char ch; };

int DebugRectOutline(const DebugRect& r, int camX, int viewW, int viewH,
    DebugCell* cells, int cap);

struct FpsCounter {
    std::chrono::steady_clock::time_point t0{};
    int   frames = 0;
    float fps = 0.f;
    float frameMs = 0.f;
};
void DebugFpsFrame(FpsCounter& c);
void DebugFpsText(const FpsCounter& c, char* buf, int cap);

bool DebugHotkey(int vk, DebugFlags& f);
