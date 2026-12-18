// 由王梓秋完成。
#ifndef EDITOR_APP_H
#define EDITOR_APP_H

#include <string>
#include <vector>

#include "level.h"

class LevelEditor
{
public:
    LevelEditor(int w = LEVEL_W, int h = LEVEL_H);

    using Preview = int (*)(const LevelData&);
    int Run(const std::string& path, Preview play = nullptr);
    bool Paint(int x, int y, char brush, bool joinStroke = false);
    bool Undo();
    bool Redo();

    bool LoadFrom(const std::string& path, std::string& err);
    bool SaveTo(const std::string& path, std::string& err);

    void SetTile(int x, int y, char c);
    bool PutGem(int x, int y);
    bool PutEnemy(int x, int y, char kind);
    bool RemoveEntityAt(int x, int y);
    bool SetSpawn(int x, int y);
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
    void UpdateView();
    void Restore(std::vector<LevelData>& from, std::vector<LevelData>& to);
    std::vector<LevelData> undo_, redo_;
    std::vector<std::string> saved_;
    int left_ = 0, top_ = 0, width_ = 0, height_ = 0, screenWidth_ = 80;
    char brush_ = '#';
    bool continuous_ = false;
    Preview preview_ = nullptr;
    void ClampCursor();

    std::vector<std::string> ComposeRows() const;
    void RemoveEntitiesAt(int x, int y);
    bool CellAvailable(int x, int y) const;

    LevelData   lv_;//保存整张地图的数据
    std::string path_;//当前编辑的关卡文件路径
    int         cx_ = 0;//当前光标所在的列和行
    int         cy_ = 0;
    std::string msg_;
    bool        dirty_ = false;//有没有还没保存的修改
    bool        showHelp_ = false;
    bool        confirmQuit_ = false;
};

#endif
