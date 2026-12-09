// =====================================================================
//  main.cpp —— 程序入口（启动器）
//
//  【负责人】D（临时）
//  【说明】  真正的游戏主循环（渲染 + 输入 + 每帧 Update）在 map.cpp 里，
//            入口是 RunGame()（A 的整合层）。菜单第 1 项就是它。
//
//  现在这个入口的作用：让 D 的三个模块（调试命令台 / 关卡校验 / 编辑器）
//  都能被单独点开跑一遍，不用等其它模块完成。
//
//  对接：
//    debug.h  —— 调试命令台（命令式调试，19 条命令）
//    level.h  —— 关卡校验（开局前查地图有没有错）
//    editor.h —— 关卡编辑器（改地图不用手敲字符）
// =====================================================================
// 【坑 1】<windows.h> 必须放在最前面。
//   原因：windows.h 里的 rpcndr.h 定义了一个全局的 byte 类型，
//   而 debug.h 里有 using namespace std，把 std::byte 也拉进来了。
//   如果先包含各种 C++ 头再包含 windows.h，编译器会报
//   "error C2872: byte: 不明确的符号"。先包含 windows.h 就没有这个问题。
#define NOMINMAX
#include <windows.h>

#include <cstdio>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

#include "debug.h"
#include "editor.h"
#include "level.h"
#include "map.h"        // RunGame()

using namespace std;

// 关卡文件的位置：相对"当前工作目录"。
// VS 里调试时工作目录是 $(ProjectDir)，也就是 our game\，所以这里写 data\level1.txt
static const char* LEVEL_PATH = "data\\level1.txt";

// ---------------------------------------------------------------------
//  小工具：打印一行分隔线
// ---------------------------------------------------------------------
static void Line()
{
    printf("--------------------------------------------------------------------\n");
}

// ---------------------------------------------------------------------
//  1. 校验地图：把 LevelChecker 的结果一次性打出来
//     这是"当工具用"的入口——队友改完地图，跑一下就知道有没有坑
// ---------------------------------------------------------------------
static bool ShowLevelReport()
{
    LevelLoader loader(LEVEL_W, LEVEL_H);
    LevelData lv;
    vector<LevelError> errs;

    bool ok = loader.Load(LEVEL_PATH, lv, errs);

    printf("\n关卡文件: %s\n", LEVEL_PATH);
    printf("载入结果: %s\n", ok ? "成功" : "失败");
    printf("%s", FormatErrors(errs).c_str());

    if (ok)
    {
        int g = 0, f = 0;
        for (size_t i = 0; i < lv.enemies.size(); ++i)
            (lv.enemies[i].kind == 'g' ? g : f)++;
        printf("  尺寸 %d x %d, 宝石 %d, 敌人 %d (巡逻 %d / 飞行 %d), 出口 %d, 出生点 (%d,%d)\n",
               lv.w, lv.h, (int)lv.gems.size(), (int)lv.enemies.size(), g, f,
               lv.exitCount, lv.spawnX, lv.spawnY);
    }
    else
    {
        printf("  图例: %s\n", LevelChecker::Legend().c_str());
    }
    return ok;
}

// ---------------------------------------------------------------------
//  2. 调试命令台
//     注意：RunLoop 是阻塞的，用户在命令台里打 quit 才回到菜单
// ---------------------------------------------------------------------
static void RunDebugConsole()
{
    DebugConsole console;
    console.RunLoop();
}

// ---------------------------------------------------------------------
//  3. 菜单
// ---------------------------------------------------------------------
static void PrintMenu()
{
    Line();
    printf("  终端骑士 —— 开发工具入口\n");
    Line();
    printf("  1. 开始游戏        （A/D 移动，SPACE 跳，SHIFT 冲刺，Q 退出）\n");
    printf("  2. 关卡编辑器      （方向键移动，字母键刷格子，F5 校验，F6 存盘）\n");
    printf("  3. 校验地图        （检查 data\\level1.txt 有没有错）\n");
    printf("  4. 调试命令台      （god / noclip / fps … 输入 help 查看）\n");
    printf("  0. 退出\n");
    Line();
    printf("请选择: ");
}

int main(int argc, char** argv)
{
    // 控制台输出用系统默认代码页（GBK），因为本文件是 GBK 保存的。
    // 编辑器内部会临时切成 UTF-8，退出时会还原。
    SetConsoleOutputCP(936);

    // 命令行直接进某个模式：our game.exe --play / --editor / --check / --debug
    if (argc > 1)
    {
        if (strcmp(argv[1], "--play") == 0)   { RunGame();                     return 0; }
        if (strcmp(argv[1], "--editor") == 0) { LevelEditor().Run(LEVEL_PATH); return 0; }
        if (strcmp(argv[1], "--check") == 0)  { ShowLevelReport();           return 0; }
        if (strcmp(argv[1], "--debug") == 0)  { RunDebugConsole();           return 0; }
    }

    for (;;)
    {
        PrintMenu();

        string choice;
        if (!getline(cin, choice)) break;    // 输入结束（例如管道）
        if (choice == "0") break;

        if (choice == "1")
        {
            RunGame();
        }
        else if (choice == "2")
        {
            LevelEditor editor;
            editor.Run(LEVEL_PATH);
        }
        else if (choice == "3")
        {
            ShowLevelReport();
        }
        else if (choice == "4")
        {
            RunDebugConsole();
        }
        else
        {
            printf("没有这个选项。\n");
        }
    }

    printf("再见。\n");
    return 0;
}