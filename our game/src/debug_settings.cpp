// 由王梓秋在ai辅助下完成。
#include "debug_settings.h"

using namespace std;

void DebugSettings::ResetRequests()
{
    tpX = -1; tpY = -1;
    giveKeys = 0;
    setHp = -1;
    roomWant = 0;
    spawnX = -1; spawnY = -1;
    killEnemies = false;
}

string DebugSettings::ToString() const
{
    string out;
    out += "god=" + to_string(god ? 1 : 0);
    out += " noclip=" + to_string(noclip ? 1 : 0);
    out += " boxes=" + to_string(boxes ? 1 : 0);
    out += " fps=" + to_string(fps ? 1 : 0);
    out += " pause=" + to_string(paused ? 1 : 0);
    out += " speed=" + to_string(speedMul);
    out += " tp=(" + to_string(tpX) + "," + to_string(tpY) + ")";
    out += " keys=" + to_string(giveKeys);
    out += " hp=" + to_string(setHp);
    out += " room=" + to_string(roomWant);
    out += " spawn=(" + to_string(spawnX) + "," + to_string(spawnY) + ")";
    out += " kill=" + to_string(killEnemies ? 1 : 0);
    return out;
}
