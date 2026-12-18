// 由王梓秋完成。
#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS
#include "classic_editor.h"

#include <windows.h>
#include <conio.h>
#include <cstdio>
#include <sstream>

namespace Classic {
using namespace std;

namespace {
const int KEY_UP    = -1;
const int KEY_DOWN  = -2;
const int KEY_LEFT  = -3;
const int KEY_RIGHT = -4;
const int KEY_F5    = -5;
const int KEY_F6    = -6;
const int KEY_DEL   = -7;

// 文件路径内部是 ANSI(GBK)，而控制台已切到 UTF-8，显示前必须转换。
string PathToUtf8(const string& path)
{
    if (path.empty()) return path;
    const int len = static_cast<int>(path.size());
    const int wideLen = MultiByteToWideChar(CP_ACP, 0, path.data(), len, nullptr, 0);
    if (wideLen <= 0) return path;
    wstring wide(wideLen, L'\0');
    MultiByteToWideChar(CP_ACP, 0, path.data(), len, wide.data(), wideLen);
    const int utf8Len = WideCharToMultiByte(CP_UTF8, 0, wide.data(), wideLen, nullptr, 0, nullptr, nullptr);
    if (utf8Len <= 0) return path;
    string utf8(utf8Len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), wideLen, utf8.data(), utf8Len, nullptr, nullptr);
    return utf8;
}
}
//构造函数
LevelEditor::LevelEditor(int w, int h)
{
    lv_.w = w;
    lv_.h = h;
    lv_.rows.assign(h, string(w, '.'));//创建全是"."的地图
    for (int x = 0; x < w; ++x) { lv_.rows[0][x] = '#'; lv_.rows[h - 1][x] = '#'; }//加一圈墙（上下）
    for (int y = 0; y < h; ++y) { lv_.rows[y][0] = '#'; lv_.rows[y][w - 1] = '#'; }//加一圈墙（左右）
    lv_.spawnX = 2;//设置初始出身点
    lv_.spawnY = h - 2;
    cx_ = lv_.spawnX;
    cy_ = lv_.spawnY;
}
//Run!，AI写的我不会
int LevelEditor::Run(const string& path)
{
    path_ = path;
   
    string err;
    if (LoadFrom(path, err))
    {
        msg_ = "已载入 " + PathToUtf8(path);
    }
    else
    {
        msg_ = err + "  —— 从空白地图开始";
        dirty_ = true;
    }

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD  oldMode = 0;
    GetConsoleMode(hOut, &oldMode);
    SetConsoleMode(hOut, oldMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);

    UINT oldCp = GetConsoleOutputCP();
    SetConsoleOutputCP(65001);

    printf("\x1b[2J");

    bool running = true;
    while (running)
    {
        Render();
        int key = ReadKey();
        running = HandleKey(key);
    }

    printf("\x1b[2J\x1b[H");
    SetConsoleOutputCP(oldCp);
    SetConsoleMode(hOut, oldMode);
    printf("编辑器已退出。%s\n", dirty_ ? "（有未保存的改动，已丢弃）" : "");
    return 0;
}
//把按键变成整数，AI写的我看懂了
int LevelEditor::ReadKey()
{
    int c = _getch();
    if (c == 0 || c == 224)
    {
        int c2 = _getch();
        switch (c2)
        {
        case 72: return KEY_UP;
        case 80: return KEY_DOWN;
        case 75: return KEY_LEFT;
        case 77: return KEY_RIGHT;
        case 63: return KEY_F5;
        case 64: return KEY_F6;
        case 83: return KEY_DEL;
        default: return 0;
        }
    }
    return c;
}
//编辑！！！
bool LevelEditor::HandleKey(int key)
{
    static bool confirmQuit = false;

    switch (key)
    {
    case KEY_LEFT:  --cx_; ClampCursor(); return true;//移动光标，ClampCursor防止越界
    case KEY_RIGHT: ++cx_; ClampCursor(); return true;
    case KEY_UP:    --cy_; ClampCursor(); return true;
    case KEY_DOWN:  ++cy_; ClampCursor(); return true;

    //放东西
    case '#': SetTile(cx_, cy_, '#'); msg_ = "放了墙";        return true;
    case '=': SetTile(cx_, cy_, '='); msg_ = "放了单向平台";  return true;
    case '.': SetTile(cx_, cy_, '.'); msg_ = "挖成空气";      return true;

    case 'o':
        msg_ = PutGem(cx_, cy_) ? "放了宝石" : "宝石已满或这一格不能放";
        return true;
    case 'g':
        msg_ = PutEnemy(cx_, cy_, 'g') ? "放了巡逻怪" : "敌人已满或这一格不能放";
        return true;
    case 'f':
        msg_ = PutEnemy(cx_, cy_, 'f') ? "放了飞行怪" : "敌人已满或这一格不能放";
        return true;
    case '@':
        SetSpawn(cx_, cy_);
        msg_ = "出生点挪到这里";
        return true;
    case 'E':
        msg_ = ToggleExit(cx_, cy_) ? "这一格现在是出口" : "出口已取消";
        return true;
    case 'x':
    case KEY_DEL:
        msg_ = RemoveEntityAt(cx_, cy_) ? "清掉了这一格上的实体" : "这一格上没有实体";
        return true;
    //检测是否能运行
    case 'v':
    case KEY_F5:
    {
        vector<LevelError> errs = Validate();//检查当前地图，把所有问题装进 errs 数组
        int nFatal = CountFatal(errs);
        if (errs.empty())
        {
            msg_ = "校验通过：这一关可以开跑";
        }
        else if (nFatal == 0)
        {
            ostringstream os;
            os << "校验通过，但有 " << errs.size() << " 条警告 —— 第一条：" << errs[0].ToString();
            msg_ = os.str();
        }
        else
        {
            ostringstream os;
            os << "有 " << nFatal << " 条错误，不能存盘直接用 —— 第一条：" << errs[0].ToString();
            msg_ = os.str();
        }
        return true;
    }
    //保存
    case 's':
    case KEY_F6:
    {
        vector<LevelError> errs = Validate();//检查当前地图，把所有问题装进 errs 数组
        //存在致命错误，就不保存
        if (CountFatal(errs) > 0)
        {
            msg_ = "有致命错误，先按 v 看看（" + errs[0].ToString() + "）";
            return true;
        }
        //调用SaveTo写文件
        string err;
        if (SaveTo(path_, err)) msg_ = "已存盘：" + PathToUtf8(path_);
        else                    msg_ = err;
        return true;
    }
    //帮助
    case 'h': showHelp_ = !showHelp_;//判断现在是否正在showhelp
        msg_ = showHelp_ ? "显示按键说明" : ""; return true;
    case 'q':
        if (dirty_ && !confirmQuit)//未保存提醒后推出
        {
            confirmQuit = true;
            msg_ = "有未保存的改动：再按一次 q 放弃并退出，或按 s 存盘";
            return true;
        }
        return false;

    default:
        return true;
    }
}
//把光标限制在地图内
void LevelEditor::ClampCursor()
{
    if (cx_ < 0) cx_ = 0;
    if (cy_ < 0) cy_ = 0;
    if (cx_ >= lv_.w) cx_ = lv_.w - 1;
    if (cy_ >= lv_.h) cy_ = lv_.h - 1;
}
//画画
void LevelEditor::Render() const
{
    string out;
    out.reserve(6000);
    out += "\x1b[H";
    //标题
    out += "关卡编辑器   ";
    out += PathToUtf8(path_);
    out += (dirty_ ? "  [未保存]" : "  [已保存]");
    out += "          (h 帮助 / q 退出)\n";
    //逐格画地图
    for (int y = 0; y < lv_.h; ++y)
    {
        for (int x = 0; x < lv_.w; ++x)
        {
            char c = TileAt(x, y);//优先画地图
            //有其他东西就覆盖
            for (size_t i = 0; i < lv_.gems.size(); ++i)
                if (lv_.gems[i].x == x && lv_.gems[i].y == y) c = 'o';
            for (size_t i = 0; i < lv_.enemies.size(); ++i)
                if (lv_.enemies[i].x == x && lv_.enemies[i].y == y) c = lv_.enemies[i].kind;
            if (x == lv_.spawnX && y == lv_.spawnY) c = '@';
            //光标用反色显示，AI写
            if (x == cx_ && y == cy_)
            {
                out += "\x1b[7m";
                out += c;
                out += "\x1b[0m";
            }
            else
            {
                out += c;
            }
        }
        out += "\n";//换行
    }
    //显示提示信息并一次性输出
    out += msg_;
    out += "\n";
    fwrite(out.data(), 1, out.size(), stdout);
    fflush(stdout);
}
//从文件加载关卡
bool LevelEditor::LoadFrom(const string& path, string& err)
{
    LevelLoader loader(lv_.w, lv_.h);
    LevelData loaded;
    vector<LevelError> errs;

    if (!loader.Load(path, loaded, errs))
    {
        err = CountFatal(errs) > 0 ? errs[0].ToString() : "读不到关卡文件";
        return false;
    }

    lv_ = loaded;
    path_ = path;
    cx_ = lv_.spawnX;
    cy_ = lv_.spawnY;
    dirty_ = false;
    return true;
}
//保存前先备份，AI辅助
bool LevelEditor::SaveTo(const string& path, string& err)
{
    if (FILE* old = fopen(path.c_str(), "rb"))
    {
        fclose(old);
        string bak = path + ".bak";
        CopyFileA(path.c_str(), bak.c_str(), FALSE);
    }

    if (!LevelLoader::Save(lv_, path, err)) return false;

    dirty_ = false;
    msg_ = "已存盘：" + PathToUtf8(path);
    return true;
}

void LevelEditor::SetTile(int x, int y, char c)
{
    if (x < 0 || y < 0 || x >= lv_.w || y >= lv_.h) return;
    if (c != '#' && c != '=' && c != '.' && c != 'E') return;

    if (c == '#') RemoveEntitiesAt(x, y);

    lv_.rows[y][x] = c;
    dirty_ = true;
}

bool LevelEditor::PutGem(int x, int y)
{
    if (x < 0 || y < 0 || x >= lv_.w || y >= lv_.h) return false;
    if (GemCount() >= LEVEL_MAX_GEMS) return false;

    for (size_t i = 0; i < lv_.gems.size(); ++i)
        if (lv_.gems[i].x == x && lv_.gems[i].y == y) return false;

    lv_.gems.push_back({ x, y });
    dirty_ = true;
    return true;
}

bool LevelEditor::PutEnemy(int x, int y, char kind)
{
    if (kind != 'g' && kind != 'f') return false;
    if (x < 0 || y < 0 || x >= lv_.w || y >= lv_.h) return false;
    if (EnemyCount() >= LEVEL_MAX_ENEMIES) return false;

    for (size_t i = 0; i < lv_.enemies.size(); ++i)
        if (lv_.enemies[i].x == x && lv_.enemies[i].y == y) return false;

    lv_.enemies.push_back({ kind, x, y });
    dirty_ = true;
    return true;
}

bool LevelEditor::RemoveEntityAt(int x, int y)
{
    bool removed = false;

    for (size_t i = lv_.gems.size(); i > 0; --i)
        if (lv_.gems[i - 1].x == x && lv_.gems[i - 1].y == y)
        {
            lv_.gems.erase(lv_.gems.begin() + (i - 1));
            removed = true;
        }

    for (size_t i = lv_.enemies.size(); i > 0; --i)
        if (lv_.enemies[i - 1].x == x && lv_.enemies[i - 1].y == y)
        {
            lv_.enemies.erase(lv_.enemies.begin() + (i - 1));
            removed = true;
        }

    if (removed) dirty_ = true;
    return removed;
}

void LevelEditor::RemoveEntitiesAt(int x, int y)
{
    RemoveEntityAt(x, y);
}

void LevelEditor::SetSpawn(int x, int y)
{
    if (x < 0 || y < 0 || x >= lv_.w || y >= lv_.h) return;
    lv_.spawnX = x;
    lv_.spawnY = y;
    dirty_ = true;
}

bool LevelEditor::ToggleExit(int x, int y)
{
    if (x < 0 || y < 0 || x >= lv_.w || y >= lv_.h) return false;

    bool nowExit = lv_.rows[y][x] != 'E';
    lv_.rows[y][x] = nowExit ? 'E' : '.';
    dirty_ = true;
    return nowExit;
}

char LevelEditor::TileAt(int x, int y) const
{
    if (x < 0 || y < 0 || x >= lv_.w || y >= lv_.h) return '#';
    if (y >= (int)lv_.rows.size() || x >= (int)lv_.rows[y].size()) return '#';
    return lv_.rows[y][x];
}

int LevelEditor::GemCount() const   { return (int)lv_.gems.size(); }
int LevelEditor::EnemyCount() const { return (int)lv_.enemies.size(); }

vector<string> LevelEditor::ComposeRows() const
{
    vector<string> rows = lv_.rows;

    auto put = [&](int x, int y, char c) {
        if (y < 0 || y >= (int)rows.size()) return;
        if (x < 0 || x >= (int)rows[y].size()) return;
        rows[y][x] = c;
    };

    put(lv_.spawnX, lv_.spawnY, '@');
    for (size_t i = 0; i < lv_.gems.size(); ++i)    put(lv_.gems[i].x, lv_.gems[i].y, 'o');
    for (size_t i = 0; i < lv_.enemies.size(); ++i) put(lv_.enemies[i].x, lv_.enemies[i].y, lv_.enemies[i].kind);

    return rows;
}

vector<LevelError> LevelEditor::Validate() const
{
    vector<LevelError> errs;
    LevelChecker checker(lv_.w, lv_.h);
    checker.Check(ComposeRows(), errs);
    return errs;
}
} // namespace Classic
