// 由王梓秋在ai辅助下完成。
#pragma once
#include <string>
#include <vector>
#include <map>
#include <memory>
#include "debug_settings.h"

using namespace std;

class DebugConsole;

class DebugCommand//一命令一派生
{
public:
    virtual ~DebugCommand() = default;

    virtual string Name()  const = 0;
    virtual string Usage() const = 0;

    virtual void Execute(const vector<string>& args, DebugConsole& console) const = 0;
};

class DebugConsole
{
public:
    DebugConsole();

    void Register(unique_ptr<DebugCommand> cmd);
    bool Execute(const string& line);
    void RunLoop();
    void RunScript(const string& path);
    void SaveTo(const string& path) const;
    void LoadFrom(const string& path);
    void PrintHelp() const;

    // 整个进程共用一份调试设置，退出命令台后不会丢失。
    static DebugSettings& Settings();

    static vector<string> Split(const string& line);

private:
    DebugCommand* Find(const string& name) const;

    map<string, unique_ptr<DebugCommand>> commands;//映射表，名字->类
};
