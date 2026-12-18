// 由郭嘉通在ai辅助下完成。
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "debug.h"
#include "editor.h"
#include "classic_editor.h"
#include "level.h"
#include "map.h"
#include "micro_light.h"

#include <filesystem>
#include <iostream>
#include <string_view>
#include <vector>

namespace {
namespace fs = std::filesystem;

class ConsoleEncoding {
public:
    ConsoleEncoding() { SetConsoleOutputCP(CP_UTF8); }
    ~ConsoleEncoding() { if (previous != 0) SetConsoleOutputCP(previous); }
private:
    UINT previous = GetConsoleOutputCP();
};

// 文件路径内部是 ANSI(GBK)，控制台输出已切到 UTF-8，显示前需要转换。
std::string PathToUtf8(const std::string& path) {
    if (path.empty()) return path;
    const int len = static_cast<int>(path.size());
    const int wideLen = MultiByteToWideChar(CP_ACP, 0, path.data(), len, nullptr, 0);
    if (wideLen <= 0) return path;
    std::wstring wide(wideLen, L'\0');
    MultiByteToWideChar(CP_ACP, 0, path.data(), len, wide.data(), wideLen);
    const int utf8Len = WideCharToMultiByte(CP_UTF8, 0, wide.data(), wideLen, nullptr, 0, nullptr, nullptr);
    if (utf8Len <= 0) return path;
    std::string utf8(utf8Len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), wideLen, utf8.data(), utf8Len, nullptr, nullptr);
    return utf8;
}

std::string DefaultLevel() {
    const fs::path source = "data/level1.txt";
    std::error_code error;
    auto find = [&](const fs::path& folder) -> fs::path {
        for (const auto& relative : {source, fs::path("our game") / source}) {
            const auto candidate = folder / relative;
            if (fs::is_regular_file(candidate, error)) return candidate;
        }
        return {};
    };
    if (const auto path = find(fs::current_path(error)); !path.empty()) return path.string();
    wchar_t executable[4096];
    const DWORD length = GetModuleFileNameW(nullptr, executable, static_cast<DWORD>(std::size(executable)));
    if (length > 0 && length < std::size(executable)) {
        auto dir = fs::path(executable).parent_path();
        while (!dir.empty()) {
            if (const auto path = find(dir); !path.empty()) return path.string();
            const auto parent = dir.parent_path();
            if (parent == dir) break;
            dir = parent;
        }
    }
    return source.string();
}

int CheckLevel(const std::string& path) {
    LevelData level;
    std::vector<LevelError> errors;
    const bool ok = LevelLoader(LEVEL_W, LEVEL_H).Load(path, level, errors);
    std::cout << "关卡 " << PathToUtf8(path) << '\n' << FormatErrors(errors);
    if (!ok) return 1;
    std::cout << "校验通过  " << level.w << 'x' << level.h << "  碎片 " << level.gems.size()
              << "  敌人 " << level.enemies.size() << '\n';
    return 0;
}

int PlayPreview(const LevelData& level) {
    char name[] = "micro_light";
    char* args[] = {name, nullptr};
    return RunMicroLight(1, args, {}, &level);
}

// 两个编辑器共用关卡格式，各自读写独立的文件。
std::string ClassicLevel(const std::string& level) {
    return (fs::path(level).parent_path() / "classic.txt").string();
}

int PlayClassic(const std::string& path) {
    std::error_code error;
    if (!fs::exists(path, error) && !error) return RunClassicGame({});
    return RunClassicGame(path);
}

int Menu(char* exe, const std::string& level) {
    const auto classic = ClassicLevel(level);
    std::string choice;
    for (;;) {
        std::cout << "\n终端骑士\n"
                     "1  开始游戏\n"
                     "2  游玩新版编辑关卡\n"
                     "3  编辑关卡（新版 · 完整游戏）\n"
                     "4  经典模式\n"
                     "5  编辑经典关卡（原版）\n"
                     "6  校验新版关卡\n"
                     "0  退出\n"
                     "选择: " << std::flush;
        if (!std::getline(std::cin, choice) || choice == "0") return 0;
        char* args[] = {exe, nullptr};
        if (choice == "1") RunMicroLight(1, args);
        else if (choice == "2") RunMicroLight(1, args, level);
        else if (choice == "3") LevelEditor().Run(level, PlayPreview);
        else if (choice == "4") PlayClassic(classic);
        else if (choice == "5") Classic::LevelEditor().Run(classic);
        else if (choice == "6") CheckLevel(level);
        else std::cout << "无效选项\n";
    }
}
}

int main(int argc, char** argv) {
    ConsoleEncoding encoding;
    if (argc == 1) return Menu(argv[0], DefaultLevel());
    if (argc > 1) {
        const std::string_view mode = argv[1];
        if (mode == "--menu") return Menu(argv[0], DefaultLevel());
        if (mode == "--debug") { DebugConsole().RunLoop(); return 0; }
        if (mode == "--classic-editor")
            return Classic::LevelEditor().Run(argc > 2 ? argv[2] : ClassicLevel(DefaultLevel()));
        if (mode == "--classic")
            return argc > 2 ? RunClassicGame(argv[2]) : PlayClassic(ClassicLevel(DefaultLevel()));
        if (mode == "--editor" || mode == "--check") {
            const std::string path = argc > 2 ? argv[2] : DefaultLevel();
            if (mode == "--editor") return LevelEditor().Run(path, PlayPreview);
            return CheckLevel(path);
        }
    }

    std::vector<char*> gameArgs{argv[0]};
    std::string level;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (i == 1 && arg == "--play") continue;
        if (arg == "--level") {
            if (i + 1 == argc || std::string_view(argv[i + 1]).starts_with('-')) {
                std::cerr << "--level 需要关卡文件路径\n";
                return 2;
            }
            level = argv[++i];
        } else gameArgs.push_back(argv[i]);
    }
    const int gameArgc = static_cast<int>(gameArgs.size());
    gameArgs.push_back(nullptr);
    return RunMicroLight(gameArgc, gameArgs.data(), level);
}
