#include "debug.h"
#include <cstdio>

int main(int argc, char** argv)
{
    char err[256];
    switch (DebugParseArgs(argc, argv, gDebug, err, sizeof(err))) {
    case DebugParse::Help:
        DebugPrintUsage(argv[0]);
        return 0;
    case DebugParse::Error:
        std::fprintf(stderr, "[DEBUG] %s\n", err);
        DebugPrintUsage(argv[0]);
        return 2;
    case DebugParse::Ok:
        break;
    }

    DebugPrintState(gDebug);
    std::printf("[main] 还没接游戏循环，先验证参数通路\n");
    return 0;
}