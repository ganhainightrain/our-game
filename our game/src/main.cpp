#include "debug.h"
#include <cstdio>

using namespace std;

int main()
{
    DebugConsole console;

    printf("===== 1. 执行脚本 cmds.txt =====\n");
    console.RunScript("cmds.txt");

    printf("\n===== 2. 保存 -> 清零 -> 读回 =====\n");
    console.SaveTo("saved.txt");
    console.Settings().ResetRequests();
    printf("清零后: %s\n", console.Settings().ToString().c_str());
    console.LoadFrom("saved.txt");
    printf("读回后: %s\n", console.Settings().ToString().c_str());

    printf("\n===== 3. 文件读不到时的异常 =====\n");
    console.Execute("exec 不存在的文件.txt");
    return 0;
}