// 由王梓秋完成。
#include "level.h"

#include <fstream>
#include <iterator>
#include <sstream>

using namespace std;

//////////////////////////////////////////////////////LevelError：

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

//////////////////////////////////////////////////////LevelChecker：

bool LevelChecker::IsTile(char c)
{
    return c == '#' || c == '=' || c == '.'
        || c == 'o' || c == 'g' || c == 'f'
        || c == '@' || c == 'E';
}

string LevelChecker::Legend()
{
    return "# 墙   = 单向平台   . 空气   o 宝石   g 巡逻怪   f 飞行怪   @ 出生点   E 出口";
}

void LevelChecker::Check(const vector<string>& lines, vector<LevelError>& out) const
{
    //小工具，懒得一个一个敲
    auto err  = [&](int line, int col, const string& msg) { out.push_back({ line, col, true,  msg }); };
    auto warn = [&](int line, int col, const string& msg) { out.push_back({ line, col, false, msg }); };
    //1.行数是否正确
    if ((int)lines.size() != h_)
    {
        err(0, 0, "总行数不对：应该有 " + to_string(h_) + " 行，实际是 "
                  + to_string(lines.size()) + " 行");
    }

    int spawns = 0, exits = 0, gems = 0, enemies = 0;

    for (int y = 0; y < (int)lines.size(); ++y)
    {
        const string& s = lines[y];//s表示第y+1行

        //2.每一行的列数是否正确
        if ((int)s.size() != w_)
        {
            err(y + 1, 0, "这一行有 " + to_string(s.size())
                          + " 个字符，应该是 " + to_string(w_) + " 个");
        }
        //一行逐个字符检查
        for (int x = 0; x < (int)s.size(); ++x)
        {
            char c = s[x];//第x+1个字符

            //3。字符是否合法
            if (!IsTile(c))
            {
                if (c == ' ')       err(y + 1, x + 1, "这里是英文空格 ' '，应该是 '.'");
                else if (c == '\t') err(y + 1, x + 1, "这里是 Tab，不是合法图形");
                else                err(y + 1, x + 1, string("不认识的字符 '") + c + "'");
                continue;
            }
            //统计出身点，敌人，宝石，出口个数
            if (c == '@') ++spawns;
            else if (c == 'E') ++exits;
            else if (c == 'o') ++gems;
            else if (c == 'g' || c == 'f') ++enemies;
        }

        //4.最上面最下面必须是墙
        if (y == 0 || y + 1 == (int)lines.size())
        {
            for (int x = 0; x < (int)s.size(); ++x)
                if (s[x] != '#')
                {
                    err(y + 1, x + 1, "最上面/最下面一行必须全是 '#'（墙破了，玩家会掉出地图）");
                    break;
                }
        }
        //5.每一行最左右边是墙
        else if (!s.empty())
        {
            if (s.front() != '#') err(y + 1, 1, "每行第一格必须是 '#'（左边界墙）");
            if (s.back()  != '#') err(y + 1, (int)s.size(), "每行最后一格必须是 '#'（右边界墙）");
        }
    }//统计完成

    //6.有且仅有一个出身点
    if (spawns == 0)      err(0, 0, "找不到出生点 '@'");
    else if (spawns > 1)  err(0, 0, "出生点 '@' 有 " + to_string(spawns) + " 个，只能有 1 个");
    //7.至少一个出口
    if (exits == 0) warn(0, 0, "没有出口 'E'，这一关永远通不了关");
    //8.出身点不能在墙里面，也不能浮空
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
    //9.宝石数，敌人合规
    if (gems > LEVEL_MAX_GEMS)
        warn(0, 0, "宝石有 " + to_string(gems) + " 颗，超过上限 "
                   + to_string(LEVEL_MAX_GEMS) + "，多出来的会被丢弃");
    if (enemies > LEVEL_MAX_ENEMIES)
        warn(0, 0, "敌人有 " + to_string(enemies) + " 个，超过上限 "
                   + to_string(LEVEL_MAX_ENEMIES) + "，多出来的会被丢弃");
}

//////////////////////////////////////////////////////LeverData:

char LevelData::at(int x, int y) const//(x,y)是什么
{
    if (x < 0 || y < 0 || x >= w || y >= h) return '#';//！？墙墙？！
    if (y >= (int)rows.size() || x >= (int)rows[y].size()) return '#';
    return rows[y][x];
}
//////////////////////////////////////////////////////LevelLoader：

vector<string> LevelLoader::SplitLines(const string& text)//把输入切成行储存在out
{
    vector<string> out;
    string cur;

    for (size_t i = 0; i < text.size(); ++i)
    {
        char c = text[i];
        if (c == '\n')
        {
            if (!cur.empty() && cur.back() == '\r') cur.pop_back();
            out.push_back(cur);
            cur.clear();
        }
        else cur += c;//把一行字符储存在cur，遇到'\n'
    }
    //可能最后一行没有'\n'
    if (!cur.empty())
    {
        if (cur.back() == '\r') cur.pop_back();
        out.push_back(cur);
    }
    return out;
}
//写err，并且把地图写入out
bool LevelLoader::Load(const string& path, LevelData& out,
                       vector<LevelError>& errs) const
{
    errs.clear();

    ifstream f(path, ios::binary);//打开文件
    if (!f)//打不开报错
    {
        errs.push_back({ 0, 0, true, "打不开文件：" + path + "（检查工作目录，见 main 里的说明）" });
        return false;
    }
    //空文件报错
    string text((istreambuf_iterator<char>(f)), istreambuf_iterator<char>());
    if (text.starts_with("\xEF\xBB\xBF")) text.erase(0, 3);
    if (text.empty())
    {
        errs.push_back({ 0, 0, true, "文件是空的：" + path });
        return false;
    }

    vector<string> lines = SplitLines(text);
    LevelChecker checker(w_, h_);
    checker.Check(lines, errs);//检测错误

    if (CountFatal(errs) > 0) return false;//有错就返回

    //无错误就复制，并且统计宝石敌人出身点出口的位置信息
    LevelData d;
    d.w = w_;
    d.h = h_;
    d.rows = lines;

    for (int y = 0; y < h_; ++y)
    {
        for (int x = 0; x < w_; ++x)
        {
            char c = d.rows[y][x];
            if (c == 'o')
            {
                if (d.gems.size() < LEVEL_MAX_GEMS) d.gems.push_back({ x, y });
                d.rows[y][x] = '.';
            }
            else if (c == 'g' || c == 'f')
            {
                if (d.enemies.size() < LEVEL_MAX_ENEMIES) d.enemies.push_back({ c, x, y });
                d.rows[y][x] = '.';
            }
            else if (c == '@')
            {
                d.spawnX = x;
                d.spawnY = y;
                d.rows[y][x] = '.';
            }
            else if (c == 'E')
            {
                ++d.exitCount;
            }
        }
    }

    out = d;
    return true;
}
//修改后保存地图
bool LevelLoader::Save(const LevelData& lv, const string& path, string& err)
{
    if (!lv.Usable())
    {
        err = "关卡数据不完整，不能保存（w/h/rows 对不上）";
        return false;
    }

    vector<string> rows = lv.rows;
    //放东西
    auto put = [&](int x, int y, char c) {
        if (y < 0 || y >= (int)rows.size()) return;
        if (x < 0 || x >= (int)rows[y].size()) return;
        rows[y][x] = c;
    };
    //复制地图
    put(lv.spawnX, lv.spawnY, '@');
    for (size_t i = 0; i < lv.gems.size(); ++i)    put(lv.gems[i].x, lv.gems[i].y, 'o');
    for (size_t i = 0; i < lv.enemies.size(); ++i) put(lv.enemies[i].x, lv.enemies[i].y, lv.enemies[i].kind);

    vector<LevelError> errors;
    LevelChecker(lv.w, lv.h).Check(rows, errors);
    if (CountFatal(errors) > 0) {
        err = FormatErrors(errors);
        return false;
    }

    ofstream f(path, ios::binary);
    if (!f)
    {
        err = "写不了文件：" + path;
        return false;
    }
    for (size_t i = 0; i < rows.size(); ++i) f << rows[i] << "\n";

    if (!f)
    {
        err = "写到一半失败了：" + path;
        return false;
    }
    return true;
}

//////////////////////////////////////////////////////FormatErrors:

string FormatErrors(const vector<LevelError>& errs)//输出错误信息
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

int CountFatal(const vector<LevelError>& errs)//统计错误个数
{
    int n = 0;
    for (size_t i = 0; i < errs.size(); ++i) if (errs[i].fatal) ++n;
    return n;
}
