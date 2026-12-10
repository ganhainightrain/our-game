// =====================================================================
//  editor.cpp —— 关卡编辑器的实现（D 部分 · 模块三）
//
//  读法建议：
//    1. 先看文件末尾的「无界面接口」——它们是纯逻辑，最容易看懂
//    2. 再看 Run / Render / HandleKey —— 这三块才和键盘、屏幕有关
//
//  一条贯穿全文件的原则：**逻辑不认识键盘**。
//  SetTile / PutGem / Validate 这些函数只要 x、y、字符，谁调用都一样。
//  键盘只是把按键翻译成这些函数调用而已。所以测试不用模拟键盘也能验逻辑。
// =====================================================================
#define NOMINMAX                    // 防止 windows.h 的 min/max 宏干扰 std
#define _CRT_SECURE_NO_WARNINGS     // 允许继续用 fopen/fopen_s 这类"不安全"的 C 函数
#include "editor.h"

#include <windows.h>
#include <conio.h>
#include <cstdio>
#include <sstream>

using namespace std;

// ---- 特殊键的返回值（ReadKey 把它们翻译成这些负数，HandleKey 才看得懂）----
namespace {
const int KEY_UP    = -1;
const int KEY_DOWN  = -2;
const int KEY_LEFT  = -3;
const int KEY_RIGHT = -4;
const int KEY_F5    = -5;    // 校验
const int KEY_F6    = -6;    // 存盘
const int KEY_DEL   = -7;    // 删除键 = 清掉这一格上的实体
}

// =====================================================================
//  0. 构造
// =====================================================================
LevelEditor::LevelEditor(int w, int h)
{
    lv_.w = w;
    lv_.h = h;
    // 先铺一张空地图：四周墙，中间空气。这样文件不存在时也能从零画一张
    lv_.rows.assign(h, string(w, '.'));
    for (int x = 0; x < w; ++x) { lv_.rows[0][x] = '#'; lv_.rows[h - 1][x] = '#'; }
    for (int y = 0; y < h; ++y) { lv_.rows[y][0] = '#'; lv_.rows[y][w - 1] = '#'; }
    lv_.spawnX = 2;
    lv_.spawnY = h - 2;
    cx_ = lv_.spawnX;
    cy_ = lv_.spawnY;
}

// =====================================================================
//  1. 交互模式
//     · 打开控制台的「虚拟终端」支持，才能用 \x1b[H 把光标挪回左上角
//     · 输出代码页临时切成 UTF-8：因为本文件是 UTF-8 保存的，
//       中文要按 UTF-8 输出才不会乱码；退出时**必须还原**，
//       否则 main 里那些 GBK 的中文会花掉
// =====================================================================
int LevelEditor::Run(const string& path)
{
    path_ = path;

    string err;
    if (LoadFrom(path, err))
    {
        msg_ = "已载入 " + path;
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

    printf("\x1b[2J");                        // 清屏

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

// =====================================================================
//  2. 读键
//     _getch() 直接从控制台读，不回显、不需要回车——这是控制台游戏和
//     "打字式编辑器"的本质区别。
//     方向键/F5 这类键会先吐一个 0 或 224（扩展键标志），真正的键码在下一个
//     字节。所以必须读两次，否则第一次读到的 224 会被当成普通字符。
// =====================================================================
int LevelEditor::ReadKey()
{
    int c = _getch();
    if (c == 0 || c == 224)
    {
        int c2 = _getch();
        switch (c2)
        {
        case 72: return KEY_UP;       // ↑
        case 80: return KEY_DOWN;     // ↓
        case 75: return KEY_LEFT;     // ←
        case 77: return KEY_RIGHT;    // →
        case 63: return KEY_F5;       // F5 校验
        case 64: return KEY_F6;       // F6 存盘
        case 83: return KEY_DEL;      // Delete 清实体
        default: return 0;            // 其它功能键忽略
        }
    }
    return c;
}

// =====================================================================
//  3. 处理一个按键
//     返回 false 表示退出主循环
// =====================================================================
bool LevelEditor::HandleKey(int key)
{
    static bool confirmQuit = false;   // 有未保存改动时要求按两次 q

    switch (key)
    {
    // ---------- 移动光标 ----------
    case KEY_LEFT:  --cx_; ClampCursor(); return true;
    case KEY_RIGHT: ++cx_; ClampCursor(); return true;
    case KEY_UP:    --cy_; ClampCursor(); return true;
    case KEY_DOWN:  ++cy_; ClampCursor(); return true;

    // ---------- 刷地形 ----------
    case '#': SetTile(cx_, cy_, '#'); msg_ = "放了墙";        return true;
    case '=': SetTile(cx_, cy_, '='); msg_ = "放了单向平台";  return true;
    case '.': SetTile(cx_, cy_, '.'); msg_ = "挖成空气";      return true;

    // ---------- 放实体 ----------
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

    // ---------- 校验 / 存盘 ----------
    case 'v':
    case KEY_F5:
    {
        vector<LevelError> errs = Validate();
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
    case 's':
    case KEY_F6:
    {
        // 允许存"有错的地图"吗？允许，但要拦住 —— 这里选择拦住致命错误，
        // 因为存盘的目的是给游戏用，带着致命错误存下去等于把炸弹递给队友
        vector<LevelError> errs = Validate();
        if (CountFatal(errs) > 0)
        {
            msg_ = "有致命错误，先按 v 看看（" + errs[0].ToString() + "）";
            return true;
        }
        string err;
        if (SaveTo(path_, err)) msg_ = "已存盘：" + path_;
        else                    msg_ = err;
        return true;
    }

    // ---------- 其它 ----------
    case 'h': showHelp_ = !showHelp_; msg_ = showHelp_ ? "显示按键说明" : ""; return true;
    case 'q':
        if (dirty_ && !confirmQuit)
        {
            confirmQuit = true;
            msg_ = "有未保存的改动：再按一次 q 放弃并退出，或按 s 存盘";
            return true;
        }
        return false;

    default:
        return true;    // 其它键忽略
    }
}

void LevelEditor::ClampCursor()
{
    if (cx_ < 0) cx_ = 0;
    if (cy_ < 0) cy_ = 0;
    if (cx_ >= lv_.w) cx_ = lv_.w - 1;
    if (cy_ >= lv_.h) cy_ = lv_.h - 1;
}

// =====================================================================
//  4. 画界面
//     技巧：整屏拼成一个字符串再一次输出，不要一个字符一次 printf ——
//     后者会闪屏，而且慢几十倍。\x1b[H 把光标挪回左上角，不重绘窗口。
// =====================================================================
void LevelEditor::Render() const
{
    string out;
    out.reserve(6000);
    out += "\x1b[H";

    // ---- 标题行 ----
    out += "关卡编辑器   ";
    out += path_;
    out += (dirty_ ? "  [未保存]" : "  [已保存]");
    out += "          (h 帮助 / q 退出)\n";

    // ---- 地图 ----
    for (int y = 0; y < lv_.h; ++y)
    {
        for (int x = 0; x < lv_.w; ++x)
        {
            char c = TileAt(x, y);

            // 实体要"盖"在地形上显示，否则画完地形就看不见宝石了
            for (size_t i = 0; i < lv_.gems.size(); ++i)
                if (lv_.gems[i].x == x && lv_.gems[i].y == y) c = 'o';
            for (size_t i = 0; i < lv_.enemies.size(); ++i)
                if (lv_.enemies[i].x == x && lv_.enemies[i].y == y) c = lv_.enemies[i].kind;
            if (x == lv_.spawnX && y == lv_.spawnY) c = '@';

            if (x == cx_ && y == cy_)
            {
                out += "\x1b[7m";    // 反色显示光标格
                out += c;
                out += "\x1b[0m";
            }
            else
            {
                out += c;
            }
        }
        out += "\n";
    }

    out += msg_;
    out += "\n";
    fwrite(out.data(), 1, out.size(), stdout);
    fflush(stdout);
}

// =====================================================================
//  5. 无界面接口
// =====================================================================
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

bool LevelEditor::SaveTo(const string& path, string& err)
{
    // 存盘前先备份：编辑器最容易"改坏了才发现"，有 .bak 就能一步退回
    if (FILE* old = fopen(path.c_str(), "rb"))
    {
        fclose(old);
        string bak = path + ".bak";
        CopyFileA(path.c_str(), bak.c_str(), FALSE);
    }

    if (!LevelLoader::Save(lv_, path, err)) return false;

    dirty_ = false;
    msg_ = "已存盘：" + path;
    return true;
}

void LevelEditor::SetTile(int x, int y, char c)
{
    if (x < 0 || y < 0 || x >= lv_.w || y >= lv_.h) return;
    if (c != '#' && c != '=' && c != '.' && c != 'E') return;   // 只接受地形字符

    // 改成实心地形时，把这一格上的实体挤掉——否则会出现"宝石埋在墙里"，
    // 物理层看不见它，玩家永远吃不到
    if (c == '#') RemoveEntitiesAt(x, y);

    lv_.rows[y][x] = c;
    dirty_ = true;
}

bool LevelEditor::PutGem(int x, int y)
{
    if (x < 0 || y < 0 || x >= lv_.w || y >= lv_.h) return false;
    if (GemCount() >= LEVEL_MAX_GEMS) return false;

    for (size_t i = 0; i < lv_.gems.size(); ++i)
        if (lv_.gems[i].x == x && lv_.gems[i].y == y) return false;   // 已经有一颗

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

// 地形 + 实体 → 完整文本行。校验和存盘都基于它，两边不会不一致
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
