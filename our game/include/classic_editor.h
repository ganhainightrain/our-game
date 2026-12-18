// 由王梓秋完成。
#ifndef CLASSIC_EDITOR_H
#define CLASSIC_EDITOR_H

#include <string>
#include <vector>

#include "level.h"

namespace Classic {
class LevelEditor
{
public:
    LevelEditor(int w = LEVEL_W, int h = LEVEL_H);

    int Run(const std::string& path);

    bool LoadFrom(const std::string& path, std::string& err);
    bool SaveTo(const std::string& path, std::string& err);

    void SetTile(int x, int y, char c);
    bool PutGem(int x, int y);
    bool PutEnemy(int x, int y, char kind);
    bool RemoveEntityAt(int x, int y);
    void SetSpawn(int x, int y);
    bool ToggleExit(int x, int y);

    char TileAt(int x, int y) const;
    int  GemCount() const;
    int  EnemyCount() const;
    bool Dirty() const { return dirty_; }
    const LevelData& Data() const { return lv_; }

    std::vector<LevelError> Validate() const;

private:
    void Render() const;
    bool HandleKey(int key);
    static int ReadKey();
    void ClampCursor();

    std::vector<std::string> ComposeRows() const;
    void RemoveEntitiesAt(int x, int y);

    LevelData   lv_;//保存整张地图的数据
    std::string path_;//当前编辑的关卡文件路径
    int         cx_ = 0;//当前光标所在的列和行
    int         cy_ = 0;
    std::string msg_;
    bool        dirty_ = false;//有没有还没保存的修改
    bool        showHelp_ = false;
};
} // namespace Classic

#endif
