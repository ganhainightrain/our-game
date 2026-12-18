// 由王梓秋完成。
#ifndef LEVEL_DATA_H
#define LEVEL_DATA_H

#include <string>
#include <vector>

const int LEVEL_W = 83;
const int LEVEL_H = 18;
const int LEVEL_MAX_GEMS = 32;
const int LEVEL_MAX_ENEMIES = 16;

struct LevelError {
    int  line = 0;
    int  col = 0;
    bool fatal = true;
    std::string msg;

    std::string Where() const;
    std::string ToString() const;
};

struct LevelGem { int x = 0, y = 0; };
struct LevelEnemy { char kind = 'g'; int x = 0, y = 0; };

struct LevelData {
    int w = 0, h = 0;
    std::vector<std::string> rows;

    std::vector<LevelGem>   gems;
    std::vector<LevelEnemy> enemies;

    int spawnX = 0, spawnY = 0;
    int exitCount = 0;

    char at(int x, int y) const;
    bool Usable() const { return w > 0 && h > 0 && (int)rows.size() == h; }
};

class LevelChecker {
public:
    LevelChecker(int w, int h) : w_(w), h_(h) {}

    void Check(const std::vector<std::string>& lines,
               std::vector<LevelError>& out) const;

    static bool IsTile(char c);
    static std::string Legend();

private:
    int w_, h_;
};

class LevelLoader {
public:
    LevelLoader(int w, int h) : w_(w), h_(h) {}

    bool Load(const std::string& path, LevelData& out,
              std::vector<LevelError>& errs) const;

    static bool Save(const LevelData& lv, const std::string& path,
                     std::string& err);

    static std::vector<std::string> SplitLines(const std::string& text);

private:
    int w_, h_;
};

std::string FormatErrors(const std::vector<LevelError>& errs);
int  CountFatal(const std::vector<LevelError>& errs);

#endif
