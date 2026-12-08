#include "debug.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <conio.h>

bool godOn = false;
bool boxesOn = false;
bool fpsOn = false;
bool noclipOn = false;
bool paused = false;

int tpX = -1, tpY = -1;
int giveKeys = 0;
int setHp = -1;
int speedMul = 1;
int roomWant = 0;
int spawnX = -1, spawnY = -1;

// ---------------- 把一行字拆成一个个单词 ----------------
int splitWords(char* line, char** words, int maxWords)
{
    int n = 0;
    char* p = line;
    while (*p != 0 && n < maxWords)
    {
        while (*p == ' ') p++;                  // 跳过空格
        if (*p == 0) break;                     // 到行尾了
        words[n] = p;                           // 这个单词从这里开始
        n++;
        while (*p != 0 && *p != ' ') p++;       // 找到单词结尾
        if (*p != 0) { *p = 0; p++; }           // 把空格改成字符串结束符
    }
    return n;
}

// ---------------- 帮助 ----------------
void debugPrintHelp()
{
    printf("可用命令：\n");
    printf("  help              显示这份帮助\n");
    printf("  state             显示当前所有开关\n");
    printf("  god               无敌 开/关\n");
    printf("  noclip            穿墙 开/关\n");
    printf("  boxes             碰撞盒 开/关\n");
    printf("  fps               帧率 开/关\n");
    printf("  pause             暂停 开/关\n");
    printf("  tp <列> <行>      传送到某格，如 tp 3 5\n");
    printf("  give <个数>       加钥匙，如 give 5\n");
    printf("  hp <数值>         设置血量，如 hp 100\n");
    printf("  speed <倍数>      游戏速度，如 speed 2\n");
    printf("  room <编号>       跳到第几关，如 room 3\n");
    printf("  spawn <列> <行>   在那个位置刷一只怪\n");
    printf("  kill              清空所有怪\n");
    printf("  cls               清屏\n");
    printf("  quit              关闭命令台\n");
}

// ---------------- 显示状态 ----------------
void debugPrintState()
{
    printf("[debug] god=%d noclip=%d boxes=%d fps=%d pause=%d speed=%d\n",
        godOn, noclipOn, boxesOn, fpsOn, paused, speedMul);
    printf("[debug] tp=(%d,%d) keys=%d hp=%d room=%d spawn=(%d,%d)\n",
        tpX, tpY, giveKeys, setHp, roomWant, spawnX, spawnY);
}

// ---------------- 执行一条命令 ----------------
bool debugExecute(char* line)
{
    char* w[8];
    int n = splitWords(line, w, 8);
    if (n == 0) return true;

    const char* cmd = w[0];

    if (strcmp(cmd, "help") == 0) { debugPrintHelp(); }
    else if (strcmp(cmd, "state") == 0) { debugPrintState(); }
    else if (strcmp(cmd, "god") == 0) { godOn = !godOn;       printf("god = %d\n", godOn); }
    else if (strcmp(cmd, "noclip") == 0) { noclipOn = !noclipOn; printf("noclip = %d\n", noclipOn); }
    else if (strcmp(cmd, "boxes") == 0) { boxesOn = !boxesOn;   printf("boxes = %d\n", boxesOn); }
    else if (strcmp(cmd, "fps") == 0) { fpsOn = !fpsOn;       printf("fps = %d\n", fpsOn); }
    else if (strcmp(cmd, "pause") == 0) { paused = !paused;     printf("pause = %d\n", paused); }

    else if (strcmp(cmd, "tp") == 0)
    {
        if (n < 3) { printf("用法: tp <列> <行>\n"); return true; }
        tpX = atoi(w[1]);
        tpY = atoi(w[2]);
        printf("传送请求: (%d,%d)\n", tpX, tpY);
    }
    else if (strcmp(cmd, "give") == 0)
    {
        if (n < 2) { printf("用法: give <个数>\n"); return true; }
        giveKeys = atoi(w[1]);
        printf("给钥匙请求: %d\n", giveKeys);
    }
    else if (strcmp(cmd, "hp") == 0)
    {
        if (n < 2) { printf("用法: hp <数值>\n"); return true; }
        setHp = atoi(w[1]);
        printf("设置血量: %d\n", setHp);
    }
    else if (strcmp(cmd, "speed") == 0)
    {
        if (n < 2) { printf("用法: speed <倍数>\n"); return true; }
        speedMul = atoi(w[1]);
        if (speedMul < 1) speedMul = 1;
        if (speedMul > 8) speedMul = 8;
        printf("速度倍率: %d\n", speedMul);
    }
    else if (strcmp(cmd, "room") == 0)
    {
        if (n < 2) { printf("用法: room <编号>\n"); return true; }
        roomWant = atoi(w[1]);
        printf("跳关请求: %d\n", roomWant);
    }
    else if (strcmp(cmd, "spawn") == 0)
    {
        if (n < 3) { printf("用法: spawn <列> <行>\n"); return true; }
        spawnX = atoi(w[1]);
        spawnY = atoi(w[2]);
        printf("刷怪请求: (%d,%d)\n", spawnX, spawnY);
    }
    else if (strcmp(cmd, "kill") == 0) { printf("清怪请求已发出\n"); }
    else if (strcmp(cmd, "cls") == 0) { system("cls"); }
    else if (strcmp(cmd, "quit") == 0 || strcmp(cmd, "exit") == 0) { return false; }
    else { printf("不认识：%s（输入 help 看命令）\n", cmd); }

    return true;
}

// ---------------- 命令台（会停下来等你敲字） ----------------
void debugConsoleLoop()
{
    char line[128];
    printf("\n=== 命令台：help 看命令，quit 退出 ===\n");
    while (true)
    {
        printf("> ");
        if (fgets(line, sizeof(line), stdin) == 0) break;   // 输入结束
        int len = (int)strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = 0;   // 去掉换行符
        if (!debugExecute(line)) break;                     // quit 了
    }
    printf("=== 命令台关闭，游戏继续 ===\n");
}

// ---------------- 读启动参数 ----------------
bool debugParseArgs(int argc, char** argv)
{
    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "-god") == 0) { godOn = true; }
        else if (strcmp(argv[i], "-boxes") == 0) { boxesOn = true; }
        else if (strcmp(argv[i], "-fps") == 0) { fpsOn = true; }
        else if (strcmp(argv[i], "-tp") == 0)
        {
            if (i + 2 >= argc) { printf("-tp 后面要跟两个数字，比如 -tp 3 5\n"); return false; }
            tpX = atoi(argv[i + 1]);
            tpY = atoi(argv[i + 2]);
            i = i + 2;
        }
        else if (strcmp(argv[i], "-give") == 0)
        {
            if (i + 1 >= argc) { printf("-give 后面要跟一个数字，比如 -give 5\n"); return false; }
            giveKeys = atoi(argv[i + 1]);
            i = i + 1;
        }
        else { printf("不认识的参数：%s\n", argv[i]); return false; }
    }
    return true;
}

// ---------------- 读快捷键 ----------------
void debugReadKeys()
{
    while (_kbhit())
    {
        int k = _getch();
        if (k >= 'A' && k <= 'Z') k = k + ('a' - 'A');
        if (k == 'g') godOn = !godOn;
        if (k == 'b') boxesOn = !boxesOn;
        if (k == 'f') fpsOn = !fpsOn;
        if (k == '`') debugConsoleLoop();     // Tab 上面那个键，打开命令台
    }
}