// 由王梓秋在ai辅助下完成。
#include "debug.h"
#include <cstdio>
#include <fstream>
#include <iostream>

using namespace std;

class GodCommand : public DebugCommand
{
public:
    string Name()  const override { return "god"; }//名字
    string Usage() const override { return "god                无敌 开/关"; }//用处
    void Execute(const vector<string>&, DebugConsole& c) const override//讲god状态写入s
    {
        DebugSettings& s = c.Settings();
        s.god = !s.god;
        printf("god = %d\n", s.god ? 1 : 0);
    }
};

class NoclipCommand : public DebugCommand
{
public:
    string Name()  const override { return "noclip"; }
    string Usage() const override { return "noclip             穿墙 开/关"; }
    void Execute(const vector<string>&, DebugConsole& c) const override
    {
        DebugSettings& s = c.Settings();
        s.noclip = !s.noclip;
        printf("noclip = %d\n", s.noclip ? 1 : 0);
    }
};

class BoxesCommand : public DebugCommand
{
public:
    string Name()  const override { return "boxes"; }
    string Usage() const override { return "boxes              画碰撞盒 开/关"; }
    void Execute(const vector<string>&, DebugConsole& c) const override
    {
        DebugSettings& s = c.Settings();
        s.boxes = !s.boxes;
        printf("boxes = %d\n", s.boxes ? 1 : 0);
    }
};

class FpsCommand : public DebugCommand
{
public:
    string Name()  const override { return "fps"; }
    string Usage() const override { return "fps                显示帧率 开/关"; }
    void Execute(const vector<string>&, DebugConsole& c) const override
    {
        DebugSettings& s = c.Settings();
        s.fps = !s.fps;
        printf("fps = %d\n", s.fps ? 1 : 0);
    }
};

class PauseCommand : public DebugCommand
{
public:
    string Name()  const override { return "pause"; }
    string Usage() const override { return "pause              暂停 开/关"; }
    void Execute(const vector<string>&, DebugConsole& c) const override
    {
        DebugSettings& s = c.Settings();
        s.paused = !s.paused;
        printf("pause = %d\n", s.paused ? 1 : 0);
    }
};
class TpCommand : public DebugCommand
{
public:
    string Name()  const override { return "tp"; }
    string Usage() const override { return "tp <列> <行>       传送到某格，如 tp 3 5"; }
    void Execute(const vector<string>& a, DebugConsole& c) const override
    {
        if (a.size() < 3) throw DebugError("用法: tp <列> <行>");

        DebugSettings& s = c.Settings();
        s.tpX = stoi(a[1]);
        s.tpY = stoi(a[2]);
        printf("传送请求: (%d,%d)\n", s.tpX, s.tpY);
    }
};

class GiveCommand : public DebugCommand
{
public:
    string Name()  const override { return "give"; }
    string Usage() const override { return "give <个数>        加钥匙，如 give 5"; }
    void Execute(const vector<string>& a, DebugConsole& c) const override
    {
        if (a.size() < 2) throw DebugError("用法: give <个数>");

        DebugSettings& s = c.Settings();
        s.giveKeys = stoi(a[1]);
        printf("给钥匙请求: %d\n", s.giveKeys);
    }
};

class HpCommand : public DebugCommand
{
public:
    string Name()  const override { return "hp"; }
    string Usage() const override { return "hp <数值>          设置血量，如 hp 100"; }
    void Execute(const vector<string>& a, DebugConsole& c) const override
    {
        if (a.size() < 2) throw DebugError("用法: hp <数值>");

        DebugSettings& s = c.Settings();
        s.setHp = stoi(a[1]);
        printf("设置血量: %d\n", s.setHp);
    }
};

class SpeedCommand : public DebugCommand
{
public:
    string Name()  const override { return "speed"; }
    string Usage() const override { return "speed <倍数>       游戏速度，如 speed 2"; }
    void Execute(const vector<string>& a, DebugConsole& c) const override
    {
        if (a.size() < 2) throw DebugError("用法: speed <倍数>");

        DebugSettings& s = c.Settings();
        s.speedMul = stoi(a[1]);
        if (s.speedMul < 1) s.speedMul = 1;
        if (s.speedMul > 8) s.speedMul = 8;
        printf("速度倍率: %d\n", s.speedMul);
    }
};

class RoomCommand : public DebugCommand
{
public:
    string Name()  const override { return "room"; }
    string Usage() const override { return "room <编号>        跳到第几关"; }
    void Execute(const vector<string>& a, DebugConsole& c) const override
    {
        if (a.size() < 2) throw DebugError("用法: room <编号>");

        DebugSettings& s = c.Settings();
        s.roomWant = stoi(a[1]);
        printf("跳关请求: %d\n", s.roomWant);
    }
};

class SpawnCommand : public DebugCommand
{
public:
    string Name()  const override { return "spawn"; }
    string Usage() const override { return "spawn <列> <行>    在那个位置刷一只怪"; }
    void Execute(const vector<string>& a, DebugConsole& c) const override
    {
        if (a.size() < 3) throw DebugError("用法: spawn <列> <行>");

        DebugSettings& s = c.Settings();
        s.spawnX = stoi(a[1]);
        s.spawnY = stoi(a[2]);
        printf("刷怪请求: (%d,%d)\n", s.spawnX, s.spawnY);
    }
};
class KillCommand : public DebugCommand
{
public:
    string Name()  const override { return "kill"; }
    string Usage() const override { return "kill               清空所有怪"; }
    void Execute(const vector<string>&, DebugConsole& c) const override
    {
        c.Settings().killEnemies = true;
        printf("清怪请求已发出\n");
    }
};

class ResetCommand : public DebugCommand
{
public:
    string Name()  const override { return "reset"; }
    string Usage() const override { return "reset              把所有一次性请求清零"; }
    void Execute(const vector<string>&, DebugConsole& c) const override
    {
        c.Settings().ResetRequests();
        printf("一次性请求已清空\n");
    }
};

class StateCommand : public DebugCommand
{
public:
    string Name()  const override { return "state"; }
    string Usage() const override { return "state              显示当前所有开关"; }
    void Execute(const vector<string>&, DebugConsole& c) const override
    {
        printf("[debug] %s\n", c.Settings().ToString().c_str());
    }
};

class HelpCommand : public DebugCommand
{
public:
    string Name()  const override { return "help"; }
    string Usage() const override { return "help               显示这份帮助"; }
    void Execute(const vector<string>&, DebugConsole& c) const override
    {
        c.PrintHelp();
    }
};

class ClsCommand : public DebugCommand
{
public:
    string Name()  const override { return "cls"; }
    string Usage() const override { return "cls                清屏"; }
    void Execute(const vector<string>&, DebugConsole&) const override
    {
        system("cls");
    }
};
class ExecCommand : public DebugCommand
{
public:
    string Name()  const override { return "exec"; }
    string Usage() const override { return "exec <文件>        执行一个脚本文本，如 exec debug.txt"; }
    void Execute(const vector<string>& a, DebugConsole& c) const override
    {
        if (a.size() < 2) throw DebugError("用法: exec <文件>");
        c.RunScript(a[1]);
    }
};

class SaveCommand : public DebugCommand
{
public:
    string Name()  const override { return "save"; }
    string Usage() const override { return "save <文件>        把当前开关存成文本"; }
    void Execute(const vector<string>& a, DebugConsole& c) const override
    {
        if (a.size() < 2) throw DebugError("用法: save <文件>");
        c.SaveTo(a[1]);
    }
};

class LoadCommand : public DebugCommand
{
public:
    string Name()  const override { return "load"; }
    string Usage() const override { return "load <文件>        从文本读回开关"; }
    void Execute(const vector<string>& a, DebugConsole& c) const override
    {
        if (a.size() < 2) throw DebugError("用法: load <文件>");
        c.LoadFrom(a[1]);
    }
};

DebugConsole::DebugConsole()//创建一个命令对象，并把它登记到命令表里
{
    Register(make_unique<HelpCommand>());
    Register(make_unique<StateCommand>());
    Register(make_unique<GodCommand>());
    Register(make_unique<NoclipCommand>());
    Register(make_unique<BoxesCommand>());
    Register(make_unique<FpsCommand>());
    Register(make_unique<PauseCommand>());
    Register(make_unique<TpCommand>());
    Register(make_unique<GiveCommand>());
    Register(make_unique<HpCommand>());
    Register(make_unique<SpeedCommand>());
    Register(make_unique<RoomCommand>());
    Register(make_unique<SpawnCommand>());
    Register(make_unique<KillCommand>());
    Register(make_unique<ResetCommand>());
    Register(make_unique<ClsCommand>());
    Register(make_unique<ExecCommand>());
    Register(make_unique<SaveCommand>());
    Register(make_unique<LoadCommand>());
}

DebugSettings& DebugConsole::Settings()//创造一个setting表共用
{
    static DebugSettings settings;
    return settings;
}

void DebugConsole::Register(unique_ptr<DebugCommand> cmd)
{
    string name = cmd->Name();//getname
    commands[name] = move(cmd);
}

DebugCommand* DebugConsole::Find(const string& name) const
{
    auto it = commands.find(name);//返回迭代器
    if (it == commands.end()) return nullptr;//找不到
    return it->second.get();//返回值（first是命令名，second是值）
}

vector<string> DebugConsole::Split(const string& line)
{
    vector<string> out;
    string word;
    for (char ch : line)//范围for循环
    {
        if (ch == ' ' || ch == '\t')
        {
            if (!word.empty()) { out.push_back(word); word.clear(); }//换行就写入out
        }
        else
        {
            word += ch;
        }
    }
    if (!word.empty()) out.push_back(word);//最后一行
    return out;
}

bool DebugConsole::Execute(const string& line)//接收玩家输入的一整行命令
{
    vector<string> args = Split(line);
    if (args.empty()) return true;

    if (args[0] == "quit" || args[0] == "exit") return false;

    DebugCommand* cmd = Find(args[0]);
    if (cmd == nullptr)
    {
        printf("不认识：%s（输入 help 看命令）\n", args[0].c_str());
        return true;
    }

    try
    {
        cmd->Execute(args, *this);//虚函数调用
    }
    catch (const exception& e)
    {
        printf("[错误] %s\n", e.what());
    }
    return true;
}

void DebugConsole::RunLoop()//命令台主循环
{
    string line;
    printf("\n=== 命令台：help 看命令，quit 退出 ===\n");//进入时输出提示
    while (true)
    {
        printf("> ");
        if (!getline(cin, line)) break;
        if (!Execute(line)) break;
    }
    printf("=== 命令台关闭，游戏继续 ===\n");
}

void DebugConsole::RunScript(const string& path)//打开一个脚本文件，逐行当作命令执行
{
    ifstream f(path);
    if (!f) { printf("[错误] 读不到脚本文件：%s\n", path.c_str()); return; }

    string line;
    while (getline(f, line))
    {
        if (line.empty() || line[0] == '#') continue;
        printf(">> %s\n", line.c_str());//打印命令名
        Execute(line);
    }
}

void DebugConsole::SaveTo(const string& path) const//保存
{
    ofstream f(path);
    if (!f) throw DebugError("写不了文件：" + path);

    const DebugSettings& settings = Settings();//写入path
    f << "god=" << (settings.god ? 1 : 0) << "\n";
    f << "noclip=" << (settings.noclip ? 1 : 0) << "\n";
    f << "boxes=" << (settings.boxes ? 1 : 0) << "\n";
    f << "fps=" << (settings.fps ? 1 : 0) << "\n";
    f << "pause=" << (settings.paused ? 1 : 0) << "\n";
    f << "speed=" << settings.speedMul << "\n";
    f << "tpX=" << settings.tpX << "\n";
    f << "tpY=" << settings.tpY << "\n";
    f << "giveKeys=" << settings.giveKeys << "\n";
    f << "setHp=" << settings.setHp << "\n";
    f << "roomWant=" << settings.roomWant << "\n";
    f << "spawnX=" << settings.spawnX << "\n";
    f << "spawnY=" << settings.spawnY << "\n";
    f << "kill=" << (settings.killEnemies ? 1 : 0) << "\n";
    printf("已保存到 %s\n", path.c_str());
}

void DebugConsole::LoadFrom(const string& path)//从保存的文本文件里读回开关设置
{
    ifstream f(path);
    if (!f) throw DebugError("读不到文件：" + path);

    DebugSettings& settings = Settings();
    string line;
    int count = 0;
    while (getline(f, line))//逐行读取
    {
        if (line.empty() || line[0] == '#') continue;//全空或者#的注释

        size_t eq = line.find('=');//找到等号位置
        if (eq == string::npos) continue;

        string key = line.substr(0, eq);
        string val = line.substr(eq + 1);
        int n = stoi(val);

        if (key == "god")      settings.god = (n != 0);
        else if (key == "noclip")   settings.noclip = (n != 0);
        else if (key == "boxes")    settings.boxes = (n != 0);
        else if (key == "fps")      settings.fps = (n != 0);
        else if (key == "pause")    settings.paused = (n != 0);
        else if (key == "speed")    settings.speedMul = n;
        else if (key == "tpX")      settings.tpX = n;
        else if (key == "tpY")      settings.tpY = n;
        else if (key == "giveKeys") settings.giveKeys = n;
        else if (key == "setHp")    settings.setHp = n;
        else if (key == "roomWant") settings.roomWant = n;
        else if (key == "spawnX")    settings.spawnX = n;
        else if (key == "spawnY")    settings.spawnY = n;
        else if (key == "kill")      settings.killEnemies = (n != 0);
        count++;
    }
    printf("已从 %s 读入 %d 项\n", path.c_str(), count);
}

void DebugConsole::PrintHelp() const//打印help
{
    printf("命令一览（共 %d 条，按字母序）：\n", (int)commands.size());
    for (const auto& [name, cmd] : commands)
    {
        printf("  %s\n", cmd->Usage().c_str());
    }
    printf("  quit               关闭命令台\n");
}
