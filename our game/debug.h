#pragma once
// ============================================================
// 最简版调试模块：全局开关 + 启动参数 + 游戏内命令台
// 只用 printf / strcmp / atoi / fgets / _getch，没有任何高级特性
// ============================================================

// ---------- 开关 ----------
extern bool godOn;      // 无敌
extern bool boxesOn;    // 画碰撞盒
extern bool fpsOn;      // 显示帧率
extern bool noclipOn;   // 穿墙
extern bool paused;     // 暂停

// ---------- 数值（-1 或 0 表示"这次没要求"） ----------
extern int tpX, tpY;    // 传送到第几格
extern int giveKeys;    // 加几把钥匙
extern int setHp;       // 把血设成多少
extern int speedMul;    // 速度倍率，默认 1
extern int roomWant;    // 跳到第几关，0 = 没要求
extern int spawnX, spawnY;   // 在哪刷怪

// ---------- 函数 ----------
bool debugParseArgs(int argc, char** argv);   // 读启动参数
void debugReadKeys();                         // 每帧调一次
int  splitWords(char* line, char** words, int maxWords);   // 拆词
bool debugExecute(char* line);                // 执行一行命令
void debugConsoleLoop();                      // 打开命令台
void debugPrintHelp();
void debugPrintState();