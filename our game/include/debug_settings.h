// 由王梓秋在ai辅助下完成。
#pragma once
#include <string>
#include <stdexcept>

using namespace std;

class DebugError : public runtime_error
{
public:
    explicit DebugError(const string& msg) : runtime_error(msg) {}
};

class DebugSettings
{
public:
    bool god = false;
    bool boxes = false;
    bool fps = false;
    bool noclip = false;
    bool paused = false;
    bool killEnemies = false;

    int tpX = -1, tpY = -1;
    int giveKeys = 0;
    int setHp = -1;
    int speedMul = 1;
    int roomWant = 0;
    int spawnX = -1, spawnY = -1;

    void ResetRequests();
    string ToString() const;
};
