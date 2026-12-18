# 《终端骑士》D 组 · 王梓秋 · 关卡工具、回放与调试

从一个文本格子是如何判对错开始，顺着校验、加载、编辑和写回读完整的数据流。然后看回放文件是怎样压缩的，最后用错误参数展示调试入口。

本篇有 **5 个连续源码段，共 655 行**。摘录包含原文件中的空行和注释，引用位置按当前工作区标注。验收时按登记表说明实际贡献。

[返回四人验收手册](终端骑士_四人代码验收手册.md)

## 源码目录

| 顺序 | 连续源码 | 行数 |
| --- | --- | ---: |
| 1 | 从地图符号到整关错误清单 | 130 |
| 2 | 完整关卡读入与保存实现 | 149 |
| 3 | 编辑器从内存改格子，到合成地图与保存 | 160 |
| 4 | 按键位掩码以及连续帧的读写 | 146 |
| 5 | 命令行参数解析与错误回退 | 70 |

## 1 从地图符号到整关错误清单

源码位于第 18 至 147 行。 [level.cpp](../our%20game/src/level.cpp#L18)

### 按执行顺序读

1. `LevelError::Where` 和 `ToString` 将存下的行列及错误级别转换为可读提示。`IsTile` 用简单的字符白名单判断当前位置使用了合法符号。
2. `Check` 先判断总行数，再逐行判断行宽，通过每一行时顺便统计出生点、出口、宝石和敌人。
3. 循环发现空格、Tab 或无法识别的字符时，记录行列位置。显示给人的行列从 1 起算，因此报告用 `y+1` 和 `x+1`。
4. 上下边界需要全是墙，中间行要检查两侧。循环后还判断出生点唯一性、出口与脚下是否有支撑、以及实体总数。
5. `err` 和 `warn` 分别保存致命错误和警告，加载层据此决定能否继续。

### 用例子检查结果

使用 `--check 'our game/data/level1.txt'` 可看到 83×18、6 个碎片和 4 个敌人。把测试副本一行中间的普通格改成 Z，工具会报告所在行列。

### 验收追问

问到「为什么不读一行就返回」时，解释校验集中收集多个错误，方便一次指出一批问题。

### 连续源码

```cpp
// 源码详解（D 第 1 段）由王梓秋完成。AI 参与范围见文件头，具体区段待核对。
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

// 成员详讲 D1：通过字符白名单验证关卡文本中的格子。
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
```


## 2 完整关卡读入与保存实现

源码位于第 154 至 302 行。 [level.cpp](../our%20game/src/level.cpp#L154)

### 按执行顺序读

1. `LevelData::at` 向查询方提供安全的格子读取。 `SplitLines` 把文件按换行拆分，去掉 Windows CRLF 中的回车，并处理末行没有换行符的情况。
2. `Load` 先打开文件并读取内容，遇到打不开或空文件时带着原因返回。读取后用 `LevelChecker` 验证地图尺寸与符号。
3. 所有致命问题都通过校验环节发现。通过后才组装临时对象，将出生点、宝石和敌人从文本中提取为坐标，实体所在格改为空地。最后才赋给 `out`。
4. `Save` 先复制地形行，再按实体的坐标把符号放回副本。写盘时每个字符串成为一行，流出错时会返回失败原因。内存中仍保存拆开的地形和实体。

### 用例子检查结果

比如第 4 列的 o 在读入时成为一条宝石坐标，地形格变成点，写文件时又在同一位置合成 o。对照自动测试里的保存后重读。

### 验收追问

老师问加载失败会不会留下半张地图，就指出 `out = d` 在全部读取和校验之后。

### 连续源码

```cpp
// 源码详解（D 第 2 段）由王梓秋完成。AI 参与范围见文件头，具体区段待核对。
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
// 成员详讲 D3：校验通过后才组装并交付地图数据。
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
```


## 3 编辑器从内存改格子，到合成地图与保存

源码位于第 290 至 449 行。 [editor.cpp](../our%20game/src/editor.cpp#L290)

### 按执行顺序读

1. `LoadFrom` 调关卡加载器，用成功的数据替换编辑状态。 `SaveTo` 写盘前尝试备份原文件，保存完成才清除待保存标志。
2. `SetTile` 检查范围、字符；涂实心墙时移除同格宝石与敌人。修改完成标记当前地图为已更改。
3. `PutGem` 与 `PutEnemy` 分开修改实体列表。两者都做边界、数量及同类坐标重复检查。删除时倒着遍历列表，移除当前元素后不影响前面的下标。
4. 设置出生点和切换出口有各自的方法。 `ComposeRows` 合成地形与实体图层供 `Validate` 调用，校验算法与加载器共用。

### 用例子检查结果

把合法位置的宝石放两次，第一次列表长度加一，第二次返回 false。随后在同格画墙，宝石会被移除。

### 验收追问

对照 `dirty_` 在修改前后和保存后的值，说明内存改动与磁盘文件写入之间的时机。

### 连续源码

```cpp
// 源码详解（D 第 3 段）由王梓秋完成。AI 参与范围见文件头，具体区段待核对。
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

// 成员详讲 D2：检查边界和字符，再写入一格并标记为待保存。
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

// 成员详讲 D4：合法、未满且不重复，才向列表追加宝石。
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
```


## 4 按键位掩码以及连续帧的读写

源码位于第 18 至 163 行。 [replay.cpp](../our%20game/src/replay.cpp#L18)

### 按执行顺序读

1. `ReplayFrame::Pack` 将支持的布尔输入压到一个字节，`Unpack` 检查每个位还原输入。例如右移掩码为 2。
2. `Replay::Record` 按步加入掩码，查询函数按下标取帧，超出已有帧时走默认防护。
3. `Save` 从第一帧开始数连续相同掩码的长度，每组写一行「连续次数 掩码」。遇到不同值就开始下一组。
4. `Load` 逐行读，跳过注释和空行，再验证次数、掩码和总帧数。通过后展开到临时列表，全部读完才替换原记录。

### 用例子检查结果

连续 18 帧按住右移，保存为一行 `18 2`，读入时还原为 18 个相同掩码。反例 `1 64` 会因掩码大于 63 被拒绝。

### 验收追问

现场可用工具自测说明这个独立回放模块支持的输入范围与保存格式。

### 连续源码

```cpp
// 源码详解（D 第 4 段）由王梓秋完成。AI 参与范围见文件头，具体区段待核对。
unsigned char ReplayFrame::Pack(const Input& in)
{
    unsigned char m = 0;
    if (in.left)          m |= 1;    // 0000 0001
    if (in.right)         m |= 2;    // 0000 0010
    if (in.jumpHeld)      m |= 4;    // 0000 0100
    if (in.jumpPressed)   m |= 8;    // 0000 1000
    if (in.dashPressed)   m |= 16;   // 0001 0000
    if (in.attackPressed) m |= 32;   // 0010 0000
    return m;
}

Input ReplayFrame::Unpack(unsigned char mask)
{
    Input in{};
    in.left          = (mask & 1) != 0;
    in.right         = (mask & 2) != 0;
    in.jumpHeld      = (mask & 4) != 0;
    in.jumpPressed   = (mask & 8) != 0;
    in.dashPressed   = (mask & 16) != 0;
    in.attackPressed = (mask & 32) != 0;
    return in;
}

// =====================================================================
//  2. 录制
// =====================================================================
void Replay::Clear()
{
    frames_.clear();
}

void Replay::Record(const Input& in)
{
    if ((int)frames_.size() >= MAX_FRAMES) return;   // 到上限就静默停止，不加长
    frames_.push_back(ReplayFrame::Pack(in));
}

float Replay::Seconds() const
{
    if (fps_ <= 0) return 0.0f;
    return (float)frames_.size() / (float)fps_;
}

Input Replay::At(size_t frame) const
{
    if (frame >= frames_.size()) return Input{};      // 越界 = 没输入，安全
    return ReplayFrame::Unpack(frames_[frame]);
}

unsigned char Replay::MaskAt(size_t frame) const
{
    if (frame >= frames_.size()) return 0;
    return frames_[frame];
}

// =====================================================================
//  3. 存盘：行程编码（RLE）
//     手感数据里"同一方向按住 0.3 秒"= 18 帧完全相同，
//     不压缩是 18 行，压缩后是「18 2」一行。
// =====================================================================
bool Replay::Save(const string& path, string& err) const
{
    ofstream f(path, ios::binary);
    if (!f)
    {
        err = "写不了回放文件：" + path;
        return false;
    }

    f << "# replay v1\n";
    f << "# fps " << fps_ << "  frames " << frames_.size() << "\n";
    f << "# 每行：重复次数 掩码(0~63)\n";

    size_t i = 0;
    while (i < frames_.size())
    {
        unsigned char m = frames_[i];
        size_t run = 1;
        while (i + run < frames_.size() && frames_[i + run] == m) ++run;   // 数相同的有几帧

        f << run << " " << (int)m << "\n";
        i += run;
    }

    if (!f)
    {
        err = "写到一半失败了：" + path;
        return false;
    }
    return true;
}

// =====================================================================
//  4. 读盘
//     容错原则：坏行只报错不崩溃；坏文件直接整体拒绝（不许半截数据进游戏）
// =====================================================================
bool Replay::Load(const string& path, string& err)
{
    ifstream f(path, ios::binary);
    if (!f)
    {
        err = "打不开回放文件：" + path;
        return false;
    }

    vector<unsigned char> loaded;
    string line;
    int lineNo = 0;

    while (getline(f, line))
    {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();   // CRLF

        if (line.empty() || line[0] == '#') continue;                // 注释 / 空行

        istringstream ss(line);
        long run = 0, mask = 0;
        if (!(ss >> run >> mask))
        {
            err = "第 " + to_string(lineNo) + " 行格式不对：应该写「次数 掩码」，实际是「" + line + "」";
            return false;
        }
        if (run <= 0 || run > 100000)
        {
            err = "第 " + to_string(lineNo) + " 行次数不合理：" + to_string(run);
            return false;
        }
        if (mask < 0 || mask > 63)
        {
            err = "第 " + to_string(lineNo) + " 行掩码超范围（0~63）：" + to_string(mask);
            return false;
        }
        if ((int)(loaded.size() + run) > MAX_FRAMES)
        {
            err = "回放太长，超过上限 " + to_string(MAX_FRAMES) + " 帧";
            return false;
        }
        loaded.insert(loaded.end(), (size_t)run, (unsigned char)mask);   // vector 批量填充
    }

    frames_ = loaded;
    return true;
}
```


## 5 命令行参数解析与错误回退

源码位于第 39 至 108 行。 [game_debug.cpp](../our%20game/src/d_tools/game_debug.cpp#L39)

### 按执行顺序读

1. `argc` 是参数数目，`argv[0]` 是程序名，从编号 1 开始解析用户传入的选项。先清空输出配置，临时结果写入 `f`。
2. 开关型参数，例如 `-god`，直接设置布尔值。需要附加值的 `--room` 和 `-tp` 先看数量，再用整数解析函数检查是否超出范围。
3. `--room` 的合法范围 1 到 11 对应玩家可见的区域号。外层程序在选择房间时才减一成数组下标。`--frames` 让测试能推进指定逻辑帧。
4. 见到未知参数或错误值返回错误消息，全部处理成功后才复制给输出。如此避免使用半套配置。

### 用例子检查结果

`--room 2` 定位泵房。直接执行 `.\build\micro_light.exe --room 12`，会输出期望 1 到 11，返回码 2。

### 验收追问

如果导师问加一个调试参数，指出新增分支、检查所需参数个数和范围，再添加正反两条测试。

### 连续源码

```cpp
// 源码详解（D 第 5 段）由王梓秋完成。部分参数解析由 AI 辅助改写。
DebugParse DebugParseArgs(int argc, char** argv, DebugFlags& out,
    char* err, int errCap) {
    // 先攒在本地，整条命令解析成功才交给调用方。这样中途报错时
    // out 仍是全关的默认值，不会有"半截配置"带进游戏。
    out = DebugFlags{};
    DebugFlags f;
    if (err && errCap > 0) err[0] = '\0';

    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        if (!a || !*a) continue;

        if (Is(a, "-h") || Is(a, "--help") || Is(a, "-help") || Is(a, "/?"))
            return DebugParse::Help;

        if (Is(a, "-god")) { f.god = true; continue; }
        if (Is(a, "-boxes")) { f.boxes = true; continue; }
        if (Is(a, "-fps")) { f.fps = true; continue; }
        if (Is(a, "--all-abilities")) { f.allAbilities = true; continue; }
        if (Is(a, "--sandbox")) { f.sandbox = true; continue; }
        // 成员详讲 D5：读取区域参数，确认数字存在并处于范围内。
        if (Is(a, "--room")) {
            if (i + 1 >= argc || !ParseInt(argv[++i], f.room, 1, Campaign::Rooms))
                return Fail(err, errCap, "--room expects a room number 1..11", nullptr);
            continue;
        }

        if (Is(a, "-give")) {
            int n = 1;
            // 只有下一个 token 是数字才吃掉它，否则 "-give -god" 里的 -god 仍然生效
            if (i + 1 < argc && argv[i + 1] && argv[i + 1][0] != '-') {
                if (!ParseInt(argv[i + 1], n, 1, 999))
                    return Fail(err, errCap, "-give needs a count 1..999, got '%s'", argv[i + 1]);
                ++i;
            }
            f.giveN = n;
            continue;
        }

        if (Is(a, "-tp")) {
            int x = 0, y = 0;
            if (i + 2 >= argc)
                return Fail(err, errCap, "-tp needs two tile coords: -tp X Y", nullptr);
            if (!ParseInt(argv[i + 1], x, 0, 4095))
                return Fail(err, errCap, "-tp X must be a tile number 0..4095, got '%s'", argv[i + 1]);
            if (!ParseInt(argv[i + 2], y, 0, 4095))
                return Fail(err, errCap, "-tp Y must be a tile number 0..4095, got '%s'", argv[i + 2]);
            f.tpX = x;
            f.tpY = y;
            i += 2;
            continue;
        }

        if (Is(a, "--frames")) {
            int n = 0;
            if (i + 1 >= argc)
                return Fail(err, errCap, "--frames N: missing count", nullptr);
            if (!ParseInt(argv[i + 1], n, 1, 1000000))
                return Fail(err, errCap, "--frames N: bad count '%s'", argv[i + 1]);
            f.runFrames = n;
            ++i;
            continue;
        }

        return Fail(err, errCap, "unknown argument '%s' (try -h)", a);
    }
    out = f;
    return DebugParse::Ok;
}
```

