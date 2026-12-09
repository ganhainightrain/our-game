// =====================================================================
//  level.cpp —— 关卡校验器的实现（D 部分 · 模块一）
//  读法建议：先看 LevelChecker::Check（规则全在那里），再看 LevelLoader::Load（串起来）
// =====================================================================
#include "level.h"

#include <fstream>
#include <iterator>
#include <sstream>

using namespace std;

// =====================================================================
//  0. 小工具
// =====================================================================
string LevelError::Where() const
{
    if (line <= 0) return "整个文件";
    ostringstream os;
    os << "第 " << line << " 行";
    if (col > 0) os << "第 " << col << " 列";
    return os.str();
}

string LevelError::ToString() const
{
    return Where() + ": " + (fatal ? "错误: " : "警告: ") + msg;
}

bool LevelChecker::IsTile(char c)
{
    // 与 map.cpp 的图例严格一致：多一个字符会被 map.cpp 判成"不认识的字符"
    return c == '#' || c == '=' || c == '.'
        || c == 'o' || c == 'g' || c == 'f'
        || c == '@' || c == 'E';
}

string LevelChecker::Legend()
{
    return "# 墙   = 单向平台   . 空气   o 宝石   g 巡逻怪   f 飞行怪   @ 出生点   E 出口";
}

// =====================================================================
//  1. 校验：一条一条规则往下走，每条规则都独立
//     —— 好处：以后想加规则，只需再追一段 if，不用改前面的
// =====================================================================
void LevelChecker::Check(const vector<string>& lines, vector<LevelError>& out) const
{
    // 局部小工具：少写半行代码
    auto err  = [&](int line, int col, const string& msg) { out.push_back({ line, col, true,  msg }); };
    auto warn = [&](int line, int col, const string& msg) { out.push_back({ line, col, false, msg }); };

    // ---- 规则 1：总行数 ----
    if ((int)lines.size() != h_)
    {
        err(0, 0, "总行数不对：应该有 " + to_string(h_) + " 行，实际是 "
                  + to_string(lines.size()) + " 行");
    }

    // ---- 规则 2、3、4：逐行逐字符 ----
    int spawns = 0, exits = 0, gems = 0, enemies = 0;

    for (int y = 0; y < (int)lines.size(); ++y)
    {
        const string& s = lines[y];

        // 规则 2：行宽
        if ((int)s.size() != w_)
        {
            err(y + 1, 0, "这一行有 " + to_string(s.size())
                          + " 个字符，应该是 " + to_string(w_) + " 个");
        }

        // 规则 3：字符合法性 + 顺便统计实体
        for (int x = 0; x < (int)s.size(); ++x)
        {
            char c = s[x];
            if (!IsTile(c))
            {
                // 不可见字符给个看得懂的提示，否则报错信息里是个空白，等于没说
                if (c == ' ')       err(y + 1, x + 1, "这里是英文空格 ' '，应该是 '.'");
                else if (c == '\t') err(y + 1, x + 1, "这里是 Tab，不是合法图形");
                else                err(y + 1, x + 1, string("不认识的字符 '") + c + "'");
                continue;
            }
            if (c == '@') ++spawns;
            else if (c == 'E') ++exits;
            else if (c == 'o') ++gems;
            else if (c == 'g' || c == 'f') ++enemies;
        }

        // 规则 4：边界墙（玩家飞出去的第一道防线）
        if (y == 0 || y + 1 == (int)lines.size())
        {
            for (int x = 0; x < (int)s.size(); ++x)
                if (s[x] != '#')
                {
                    err(y + 1, x + 1, "最上面/最下面一行必须全是 '#'（墙破了，玩家会掉出地图）");
                    break;   // 一行只报一次，免得刷屏
                }
        }
        else if (!s.empty())
        {
            if (s.front() != '#') err(y + 1, 1, "每行第一格必须是 '#'（左边界墙）");
            if (s.back()  != '#') err(y + 1, (int)s.size(), "每行最后一格必须是 '#'（右边界墙）");
        }
    }

    // ---- 规则 5：出生点有且只有一个 ----
    if (spawns == 0)      err(0, 0, "找不到出生点 '@'");
    else if (spawns > 1)  err(0, 0, "出生点 '@' 有 " + to_string(spawns) + " 个，只能有 1 个");

    // ---- 规则 6：至少有一个出口 ----
    if (exits == 0) warn(0, 0, "没有出口 'E'，这一关永远通不了关");

    // ---- 规则 7：出生点脚下要有地板（否则开局直接掉下去）----
    for (int y = 0; y < (int)lines.size(); ++y)
    {
        for (int x = 0; x < (int)lines[y].size(); ++x)
        {
            if (lines[y][x] != '@') continue;

            if (y + 1 >= (int)lines.size())
            {
                err(y + 1, x + 1, "出生点在最底下一行，脚下没有地板");
            }
            else
            {
                char below = (x < (int)lines[y + 1].size()) ? lines[y + 1][x] : '#';
                if (below != '#' && below != '=')
                    warn(y + 1, x + 1, string("出生点脚下是 '") + below + "'，开局会直接掉下去");
            }
        }
    }

    // ---- 规则 8：实体数量上限（超了 map.cpp 会静默丢弃）----
    if (gems > LEVEL_MAX_GEMS)
        warn(0, 0, "宝石有 " + to_string(gems) + " 颗，超过上限 "
                   + to_string(LEVEL_MAX_GEMS) + "，多出来的会被丢弃");
    if (enemies > LEVEL_MAX_ENEMIES)
        warn(0, 0, "敌人有 " + to_string(enemies) + " 个，超过上限 "
                   + to_string(LEVEL_MAX_ENEMIES) + "，多出来的会被丢弃");
}

// =====================================================================
//  2. LevelData::at —— 物理层唯一入口
//     越界当墙：这样 MoveX/MoveY 不会因为负下标访问到野内存
// =====================================================================
char LevelData::at(int x, int y) const
{
    if (x < 0 || y < 0 || x >= w || y >= h) return '#';
    if (y >= (int)rows.size() || x >= (int)rows[y].size()) return '#';
    return rows[y][x];
}

// =====================================================================
//  3. 文本 → 行
//     Windows 的 txt 是 CRLF，直接按 '\n' 切会留下 '\r'，
//     导致"每行 84 个字符"这种莫名其妙的报错。
// =====================================================================
vector<string> LevelLoader::SplitLines(const string& text)
{
    vector<string> out;
    string cur;

    for (size_t i = 0; i < text.size(); ++i)
    {
        char c = text[i];
        if (c == '\n')
        {
            if (!cur.empty() && cur.back() == '\r') cur.pop_back();  // 去掉 CRLF 的 \r
            out.push_back(cur);
            cur.clear();
        }
        else cur += c;
    }
    // 最后一行可能没有换行符
    if (!cur.empty())
    {
        if (cur.back() == '\r') cur.pop_back();
        out.push_back(cur);
    }
    return out;
}

// =====================================================================
//  4. 读文件 → 校验 → 填数据
//     校验不过就一个字符都不填，避免"半成品数据"流进游戏
// =====================================================================
bool LevelLoader::Load(const string& path, LevelData& out,
                       vector<LevelError>& errs) const
{
    errs.clear();

    // ---- 4.1 读整个文件 ----
    ifstream f(path, ios::binary);
    if (!f)
    {
        errs.push_back({ 0, 0, true, "打不开文件：" + path + "（检查工作目录，见 main 里的说明）" });
        return false;
    }
    string text((istreambuf_iterator<char>(f)), istreambuf_iterator<char>());
    if (text.empty())
    {
        errs.push_back({ 0, 0, true, "文件是空的：" + path });
        return false;
    }

    // ---- 4.2 切行 + 校验 ----
    vector<string> lines = SplitLines(text);
    LevelChecker checker(w_, h_);
    checker.Check(lines, errs);

    if (CountFatal(errs) > 0) return false;

    // ---- 4.3 填数据：把实体从地形里抠出来 ----
    LevelData d;
    d.w = w_;
    d.h = h_;
    d.rows = lines;

    for (int y = 0; y < h_; ++y)
    {
        for (int x = 0; x < w_; ++x)
        {
            char c = d.rows[y][x];
            if (c == 'o')                       // 宝石
            {
                d.gems.push_back({ x, y });
                d.rows[y][x] = '.';
            }
            else if (c == 'g' || c == 'f')      // 敌人
            {
                d.enemies.push_back({ c, x, y });
                d.rows[y][x] = '.';
            }
            else if (c == '@')                  // 出生点
            {
                d.spawnX = x;
                d.spawnY = y;
                d.rows[y][x] = '.';
            }
            else if (c == 'E')                  // 出口留在原地
            {
                ++d.exitCount;
            }
        }
    }

    out = d;
    return true;
}

// =====================================================================
//  5. 写回文件：实体重新摆回格子里
//     编辑器改完地形要存盘，走的就是这个函数
// =====================================================================
bool LevelLoader::Save(const LevelData& lv, const string& path, string& err)
{
    if (!lv.Usable())
    {
        err = "关卡数据不完整，不能保存（w/h/rows 对不上）";
        return false;
    }

    // 5.1 拷一份地形，再把实体摆回去
    vector<string> rows = lv.rows;

    auto put = [&](int x, int y, char c) {
        if (y < 0 || y >= (int)rows.size()) return;
        if (x < 0 || x >= (int)rows[y].size()) return;
        rows[y][x] = c;
    };

    put(lv.spawnX, lv.spawnY, '@');
    for (size_t i = 0; i < lv.gems.size(); ++i)    put(lv.gems[i].x, lv.gems[i].y, 'o');
    for (size_t i = 0; i < lv.enemies.size(); ++i) put(lv.enemies[i].x, lv.enemies[i].y, lv.enemies[i].kind);
    // 出口 'E' 本来就留在地形 rows 里，不用重新摆

    // 5.2 逐行写出
    ofstream f(path, ios::binary);
    if (!f)
    {
        err = "写不了文件：" + path;
        return false;
    }
    for (size_t i = 0; i < rows.size(); ++i) f << rows[i] << "\n";   // ofstream 析构时自动 flush + close

    if (!f)
    {
        err = "写到一半失败了：" + path;
        return false;
    }
    return true;
}

// =====================================================================
//  6. 结果汇总
// =====================================================================
string FormatErrors(const vector<LevelError>& errs)
{
    if (errs.empty()) return "（没有任何问题，可以开跑）\n";

    ostringstream os;
    int nFatal = 0, nWarn = 0;
    for (size_t i = 0; i < errs.size(); ++i)
    {
        os << "  " << errs[i].ToString() << "\n";
        if (errs[i].fatal) ++nFatal; else ++nWarn;
    }
    os << "  —— 错误 " << nFatal << " 条，警告 " << nWarn << " 条\n";
    return os.str();
}

int CountFatal(const vector<LevelError>& errs)
{
    int n = 0;
    for (size_t i = 0; i < errs.size(); ++i) if (errs[i].fatal) ++n;
    return n;
}
