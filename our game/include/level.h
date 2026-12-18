// 由王梓秋完成。
#ifndef LEVEL_DATA_H
#define LEVEL_DATA_H

#include <string>
#include <vector>

const int LEVEL_W = 83;
const int LEVEL_H = 18;
const int LEVEL_MAX_GEMS = 32;
const int LEVEL_MAX_ENEMIES = 16;

//用于输出错误信息
struct LevelError {
    int  line = 0;     //行，0表示整个文件
    int  col = 0;      //列（如果有
    bool fatal = true; //警告or错误
    std::string msg;

    std::string Where() const;
    std::string ToString() const;
};

struct LevelGem { int x = 0, y = 0; };//宝石位置
struct LevelEnemy { char kind = 'g'; int x = 0, y = 0; };//怪物种类，位置

//地图类（包含行列数，宝石位置，敌人位置，出身点（spawnxy），出口）
struct LevelData {
    int w = 0, h = 0;
    std::vector<std::string> rows;

    std::vector<LevelGem>   gems;
    std::vector<LevelEnemy> enemies;

    int spawnX = 0, spawnY = 0;
    int exitCount = 0;

    char at(int x, int y) const;//(x,y)是什么
    bool Usable() const { return w > 0 && h > 0 && (int)rows.size() == h; }
};

//地图检测类
class LevelChecker {
public:
    LevelChecker(int w, int h) : w_(w), h_(h) {}

    //检测地图信息是否合规，错误或者警告写入out
    void Check(const std::vector<std::string>& lines,
               std::vector<LevelError>& out) const;

    static bool IsTile(char c);//检测字符是否合法
    static std::string Legend();//展示全部合法字符

private:
    int w_, h_;
};

//地图加载类
class LevelLoader {
public:
    LevelLoader(int w, int h) : w_(w), h_(h) {}
    //加载，把地图写入out
    bool Load(const std::string& path, LevelData& out,
              std::vector<LevelError>& errs) const;
    //保存
    static bool Save(const LevelData& lv, const std::string& path,
                     std::string& err);
    //读取，讲text切成一行行写入
    static std::vector<std::string> SplitLines(const std::string& text);

private:
    int w_, h_;
};

std::string FormatErrors(const std::vector<LevelError>& errs);
int  CountFatal(const std::vector<LevelError>& errs);

#endif
