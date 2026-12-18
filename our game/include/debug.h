// 由王梓秋在ai辅助下完成。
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

    DebugSettings& Settings() { return settings; }
    const DebugSettings& Settings() const { return settings; }

    static vector<string> Split(const string& line);

private:
    DebugCommand* Find(const string& name) const;

    DebugSettings settings;
    map<string, unique_ptr<DebugCommand>> commands;
};