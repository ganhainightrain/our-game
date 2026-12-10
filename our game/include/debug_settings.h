#pragma once
#include <string>
#include <stdexcept>

using namespace std;   // 之后 string/vector/map 都不用再带前缀

// 参数写错、文件打不开时抛这个异常（继承标准库的 runtime_error）
class DebugError : public runtime_error
{
public:
    explicit DebugError(const string& msg) : runtime_error(msg) {}
};

// ============================================================
// 所有调试开关的集合：只有数据 + 两个小方法（职责单一）
// ============================================================
class DebugSettings
{
public:
    bool god = false;
    bool boxes = false;
    bool fps = false;
    bool noclip = false;
    bool paused = false;

    int tpX = -1, tpY = -1;
    int giveKeys = 0;
    int setHp = -1;
    int speedMul = 1;
    int roomWant = 0;
    int spawnX = -1, spawnY = -1;

    void ResetRequests();         //初始化6个int
    string ToString() const;      //把所有开关拼成一行字符串，如 god=1 noclip=0 ... tp=(3,5)
};