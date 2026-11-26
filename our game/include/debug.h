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
// 头文件里只放"声明"（长什么样），函数体全在 debug.cpp。
// 这样谁 include 它都不会多出一份代码，也不会因为重复定义打架。

#include <chrono>
// 下面 FpsCounter 里要用 std::chrono::steady_clock::time_point，
// 所以这个头必须在这里 include，不能让用的人自己记着补。

struct DebugFlags {
    // 这个结构体就是"调试开关的全部状态"。
    // 游戏每一帧想知道"我现在无敌吗"，读这里的 god 就行，
    // 不需要认识 debug 模块内部怎么工作的。
    bool god = false;   // -god          无敌
    bool boxes = false;   // -boxes        画碰撞盒
    bool fps = false;   // -fps          显示帧率
    int  giveN = 0;       // -give [N]     给 N 把钥匙（省略 N 就是 1）
    int  tpX = -1;      // -tp X Y       传送到格坐标；-1 表示没指定
    int  tpY = -1;
    int  runFrames = 0;   // --frames N    跑 N 帧后退出（自动测试用）
};
// 为什么 tpX/tpY 的"没指定"用 -1 而不是 0：
// 格坐标 (0,0) 是左上角，那是合法位置。用 0 当哨兵会分不清
// "用户没传 -tp" 和 "用户传了 -tp 0 0"，所以拿 -1 当"没传"。
// 为什么 runFrames 用 0：跑 0 帧没有意义，0 天然就等于"不限制帧数"。

// 全组只读。只有 debug 模块解析参数、和 F1..F3 热键会写它。
extern DebugFlags gDebug;

enum class DebugParse { Ok, Help, Error };
// 解析命令行的三种结局，不能用一个 bool 表示：
//   Ok    —— 参数都对，接着去玩游戏
//   Help  —— 用户敲了 -h，这是"成功"但必须打印用法然后退出（退出码 0）
//   Error —— 参数不对，打印错误然后退出（退出码 2）
// 和 bool 的区别：enum class 有自己的类型，不会悄悄变成 int，
// 也不会和别的枚举里的 Ok 撞名；少写一个分支编译器还会提醒你。

// 解析 argv。Error 时 err 里放一句给人看的话（不带换行）。
// 进来先清空 out，所以失败不会留下"半截状态"。
DebugParse DebugParseArgs(int argc, char** argv, DebugFlags& out,
    //int argc —— 参数个数，包含 argv[0]
    //char** argv —— 参数字符串数组；argv[0] 是 exe 自己的路径，不是选项
    //DebugFlags& out —— 解析结果往这里写（& 是引用，写的就是外面那个变量）
    //char* err —— 出错时把话写进这块缓冲区，调用方自己决定怎么显示
    //int errCap —— err 一共能放多少字节（包括结尾那个 '\0'）
    char* err, int errCap);

void DebugPrintUsage(const char* exeName);
//void DebugPrintUsage —— 打印"怎么用"。全 ASCII，内容由 debug.cpp 定

void DebugPrintState(const DebugFlags& f);
//void DebugPrintState —— 把当前开关打成一行，方便复制进 bug 单

// -tp 的落地：从 (wantX,wantY) 起螺旋往外找一格能站的地方。
// 找不到（8 格内全是墙）返回 false，调用方保持原位。
typedef bool (*DebugBlockedFn)(int tileX, int tileY, void* user);
// 这是"函数指针类型"，名字叫 DebugBlockedFn。拆开读：
//   bool        —— 它返回 bool：挡住人了没
//   (*...)      —— 这是一个指针，指向函数
//   (int,int,void*) —— 参数是两个格坐标 + 一个 void* 上下文
// 为什么要绕这一圈，而不直接传地图进来：debug 模块不认识 char map、
// 也不认识 TileMapView 还是 gMap。它只会问一句"这一格挡人吗"，
// 答案由游戏那边提供。这样 debug.cpp 才能在没有 Map.cpp 的情况下编译。
// void* user 是"你自己带过去的私有数据"（一般就是地图指针），
// 这样回调能拿到地图，又不需要全局变量。

bool DebugFindFreeTile(DebugBlockedFn blocked, void* user,
    int mapW, int mapH,
    int wantX, int wantY,
    int& outX, int& outY);
// 传进来：想去哪儿（wantX,wantY）、地图多大（mapW,mapH）、怎么判挡人（blocked）
// 传出去：真正能站的那一格（outX,outY），返回值告诉你找到了没有

// -boxes：只算、不画。给你一串屏幕格坐标，你自己 put()。
// 这样它能单测，也不依赖渲染层。
struct DebugRect { float x, y, w, h; };          // 世界坐标（tile 为单位）
struct DebugCell { int sx, sy; char ch; };      // 屏幕格坐标 + 字符
// DebugRect 用 float：世界里的位置是小数（站在 2.5 格这种）。
// DebugCell 用 int：屏幕上是第几行第几列，只能是整数。
// 世界→屏幕的换算在 DebugRectOutline 里做完，渲染层拿到的是现成格坐标，
// 只需要 put(sx, sy, ch) 就完事，不用再碰相机。

// 把 rect 的外框换算成屏幕格，裁剪到 [0,viewW) x [0,viewH)，
// 最多写 cap 个，返回实际写入数量。
int DebugRectOutline(const DebugRect& r, int camX, int viewW, int viewH,
    //const DebugRect& r —— 要画的盒子，世界坐标
    //int camX —— 相机左边缘在哪一格（本作只有横向相机）
    //int viewW/viewH —— 屏幕可视区多大，超出这个范围的点要丢掉
    //DebugCell* cells —— 结果写进这个数组，内存由调用方准备
    //int cap —— 数组最多能放几个，防止写越界
    DebugCell* cells, int cap);
// 返回"实际写了几个"，调用方照这个数循环 put()，不用自己判断边界。

// -fps：0.5 秒一个统计窗口，窗口内不报数就沿用上一次的。
struct FpsCounter {
    std::chrono::steady_clock::time_point t0{};
    // t0 = 这一轮窗口从哪一刻开始计时。{} 就是全零，代表"还没开始"
    int   frames = 0;   // 这一轮窗口里画了几帧
    float fps = 0.f;    // 算出来的帧率（窗口满 0.5 秒才更新）
    float frameMs = 0.f;   // 平均一帧多少毫秒
};
void DebugFpsFrame(FpsCounter& c);
// 每画完一帧调一次。它自己计时，满 0.5 秒才刷新 fps / frameMs。
void DebugFpsText(const FpsCounter& c, char* buf, int cap);
// 把数字变成 "FPS 60.0  16.7ms" 这种字符串写进 buf，自己不 printf。
// 因为"打在屏幕第几行"是渲染层的事，debug 模块不该决定。

// F1 帧率 / F2 碰撞盒 / F3 无敌。返回 true 表示这个键归我管。
bool DebugHotkey(int vk, DebugFlags& f);
//int vk —— 虚拟键码，0x70 / 0x71 / 0x72 就是 F1 / F2 / F3
// 返回 true 的用处：输入层可以从上往下问一圈"这个键你要不要"，
// 有人认领就不再往下传，免得一个键被两套系统同时响应。
