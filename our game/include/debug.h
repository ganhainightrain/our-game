#pragma once
#include <string>
#include <vector>
#include <map>
#include <memory>
#include "debug_settings.h"

using namespace std;

class DebugConsole;

class DebugCommand
{
public:
    virtual ~DebugCommand() = default;

    virtual string Name()  const = 0;          //返回命令名，如 "god"
    virtual string Usage() const = 0;          //返回用法说明，help 打印的就是它

    // 参数列表 + 命令台。命令想改开关就 console.Settings().xxx = ...
    virtual void Execute(const vector<string>& args, DebugConsole& console) const = 0;
};

// ============================================================
// 命令台：管理所有命令，并持有唯一的 DebugSettings
// ============================================================
class DebugConsole
{
public:
    DebugConsole();                                     // 构造时把命令全部注册好

    void Register(unique_ptr<DebugCommand> cmd);        // 加一条命令
    bool Execute(const string& line);                   // 执行一行；false = 退出
    void RunLoop();                                     // 命令台（阻塞式）
    void RunScript(const string& path);                 // 从 txt 批量执行
    void SaveTo(const string& path) const;              // 设置存成 txt
    void LoadFrom(const string& path);                  // 从 txt 读设置
    void PrintHelp() const;

    DebugSettings& Settings() { return settings; }      //返回DebugSettings的引用
    const DebugSettings& Settings() const { return settings; }

    static vector<string> Split(const string& line);

private:
    DebugCommand* Find(const string& name) const;

    DebugSettings settings;
    map<string, unique_ptr<DebugCommand>> commands;   // 名字 -> 命令
};