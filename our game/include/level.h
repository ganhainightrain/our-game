// =====================================================================
//  level.h —— 关卡数据 + 关卡校验器（D 部分 · 模块一）
//
//  它解决的问题：地图是"人工敲出来的 18 行字符串"，敲错一个字符，
//  游戏就会闪退或者根本跑不起来。本模块负责在开局前把错误全找出来，
//  并告诉队友"第几行第几列错了、为什么错"。
//
//  对接关系：
//    · A 的 map.cpp   —— 图例与尺寸（# = . o g f @ E，83 列 × 18 行）
//    · B 的 physics.h —— TileMapView 需要 const char* const* rows
//    · D 的编辑器      —— 编辑器输出 LevelData，保存前先用本模块校验
// =====================================================================
#ifndef LEVEL_DATA_H
#define LEVEL_DATA_H

#include <string>
#include <vector>

// ---- 一、地图规格：必须和 map.cpp 的 MAP_W / MAP_H 一致 ----
const int LEVEL_W = 83;             // 每行字符数
const int LEVEL_H = 18;             // 总行数
const int LEVEL_MAX_GEMS = 32;      // 和 map.cpp 的 gGems[32] 对齐
const int LEVEL_MAX_ENEMIES = 16;   // 和 map.cpp 的 gEnemies[16] 对齐

// ---- 二、一条检查结果 ----
//  error 和 warning 的区别：
//    fatal = true  错误 —— 载入直接失败，游戏不许开始
//    fatal = false 警告 —— 能跑，但大概率是个坑（比如出生点悬空）
struct LevelError {
    int  line = 0;        // 1 起；0 表示"不针对某一行"
    int  col = 0;         // 1 起；0 表示"整行"
    bool fatal = true;
    std::string msg;

    std::string Where() const;     // "第 7 行第 24 列" / "第 7 行" / "整个文件"
    std::string ToString() const;  // "第 7 行第 24 列: 错误: 不认识的字符 'x'"
};

// ---- 三、地形里的实体（抽出来后，地形格子里变回 '.'）----
struct LevelGem { int x = 0, y = 0; };
struct LevelEnemy { char kind = 'g'; int x = 0, y = 0; };   // 'g' 巡逻  'f' 飞行

// ---- 四、载入结果 ----
struct LevelData {
    int w = 0, h = 0;
    std::vector<std::string> rows;   // 运行时地形：实体已抽走，只剩 # = . E

    std::vector<LevelGem>   gems;
    std::vector<LevelEnemy> enemies;

    int spawnX = 0, spawnY = 0;
    int exitCount = 0;

    char at(int x, int y) const;     // 越界一律当墙，方便直接喂给物理
    bool Usable() const { return w > 0 && h > 0 && (int)rows.size() == h; }
};

// ---- 五、校验器：只检查，不修改，不读文件 ----
class LevelChecker {
public:
    LevelChecker(int w, int h) : w_(w), h_(h) {}

    // 把 lines 逐条检查，结果追加进 out（out 不清空，方便合并多个来源）
    void Check(const std::vector<std::string>& lines,
               std::vector<LevelError>& out) const;

    static bool IsTile(char c);          // 是不是图例里的字符
    static std::string Legend();         // 图例说明，报错时一起打印

private:
    int w_, h_;
};

// ---- 六、加载器：读文件 → 校验 → 填数据 / 回写文件 ----
class LevelLoader {
public:
    LevelLoader(int w, int h) : w_(w), h_(h) {}

    // 成功返回 true 并填满 out；失败返回 false，错误都写进 errs
    bool Load(const std::string& path, LevelData& out,
              std::vector<LevelError>& errs) const;

    // 把 LevelData 写回文本（实体重新摆回格子里），给编辑器用
    static bool Save(const LevelData& lv, const std::string& path,
                     std::string& err);

    // 文本 → 行（处理 CRLF、去掉末尾空行）
    static std::vector<std::string> SplitLines(const std::string& text);

private:
    int w_, h_;
};

// ---- 七、把检查结果拼成一段可打印的文本 ----
std::string FormatErrors(const std::vector<LevelError>& errs);
int  CountFatal(const std::vector<LevelError>& errs);

#endif // LEVEL_DATA_H
