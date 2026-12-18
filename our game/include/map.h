// 由郭嘉通在ai辅助下完成。
#ifndef GAME_MAP_H
#define GAME_MAP_H

#include "level.h"
#include "physics.h"

#include <string>
#include <vector>

const int MAP_W = LEVEL_W;
const int MAP_H = LEVEL_H;
const int VIEW_W = 40;
const int VIEW_H = 18;

struct ClassicGem {
    int  x = 0, y = 0;
    bool taken = false;
};

struct ClassicEnemy {
    char  kind  = 'g';
    float x = 0.0f, y = 0.0f;
    int   dir   = -1;
    float baseY = 0.0f;
    float t     = 0.0f;
    bool  alive = true;
};

class GameMap {
public:
    GameMap();

    bool Load(const std::string& path, std::string& err);
    bool LoadBuiltIn(std::string& err);

    const TileMapView& View() const { return view_; }
    char TileAt(int x, int y) const;
    bool IsSolid(int x, int y) const;
    bool IsOneWay(int x, int y) const;

    int Width() const { return w_; }
    int Height() const { return h_; }
    int SpawnX() const { return spawnX_; }
    int SpawnY() const { return spawnY_; }

    int  GemTotal() const { return (int)gems_.size(); }
    int  GemLeft() const;
    const ClassicGem& GemAt(int i) const { return gems_[i]; }
    int  CollectGems(float x, float y, float w, float h);

    int    EnemyTotal() const { return (int)enemies_.size(); }
    ClassicEnemy& EnemyAt(int i) { return enemies_[i]; }
    const ClassicEnemy& EnemyAt(int i) const { return enemies_[i]; }
    void   UpdateEnemies(float dt, float gravitySpeed = 4.0f);

    int  ExitCount() const { return exitCount_; }
    bool AtExit(float x, float y, float w, float h) const;

private:
    bool FillFromLines(const std::vector<std::string>& lines, std::string& err);
    void BuildView();

    int  w_ = 0, h_ = 0;

    char grid_[MAP_H][MAP_W + 1];

    std::vector<const char*> rowPtrs_;
    TileMapView view_;

    std::vector<ClassicGem>   gems_;
    std::vector<ClassicEnemy> enemies_;

    int spawnX_ = 2, spawnY_ = 15;
    int exitCount_ = 0;
};

int RunClassicGame(const std::string& levelPath);

#endif
