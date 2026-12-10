// =====================================================================
//  map.h —— 地图与整合（A 部分）
//
//  【负责人】A
//  【模块】地图数据 / 实体 / 摄像机 / 整合入口
//
//  这一层是"世界"：地形长什么样、宝石在哪、敌人在哪、出生点在哪、
//  镜头跟到哪儿。它**不关心**物理怎么算（B 的 physics.h），
//  也不关心键盘怎么读（整合层里读一次，翻译成 Input 交给 B）。
//
//  对接关系：
//    · B 的 physics.h  —— 我把地形包成 TileMapView 交给它（见 View()）
//    · B 的 player.h   —— 我把 Input 交给 Player::Update
//    · D 的 level.h    —— 我从 LevelLoader 读 data\level1.txt，不再手敲地图
//    · D 的编辑器      —— 改完地图存盘，这里直接就能玩到新地图
//    · C 的表现层      —— RunGame() 里的渲染是骨架，C 接过去做美化
//
//  为什么尺寸不自己定义：
//    LEVEL_W / LEVEL_H 在 D 的 level.h 里，是"全项目唯一的一份"。这里用
//    别名引用它，而不是再写一遍 83 —— 万一以后地图改宽，只改一处。
// =====================================================================
#ifndef GAME_MAP_H
#define GAME_MAP_H

#include "level.h"
#include "physics.h"

#include <string>
#include <vector>

// ---- 一、尺寸常量 ----
const int MAP_W = LEVEL_W;      // 83 列
const int MAP_H = LEVEL_H;      // 18 行
const int VIEW_W = 40;          // 视口宽（格），80 终端列 ÷ 2 字符
const int VIEW_H = 18;          // 视口高（行），和地图等高，竖向不用滚

// ---- 二、实体 ----
//  宝石：只要 x / y / 是否被吃掉
struct ClassicGem {
    int  x = 0, y = 0;
    bool taken = false;
};

//  敌人：
//    kind = 'g' 巡逻怪 —— 在平台上左右走，撞墙或到边缘就转身
//    kind = 'f' 飞行怪 —— 越过墙，上下正弦浮动
//    baseY / t 是飞行怪用的：baseY 记住原始高度，t 是累计时间
struct ClassicEnemy {
    char  kind  = 'g';
    float x = 0.0f, y = 0.0f;   // 浮点：巡逻怪一帧只走 0.05 格，整数会把位移吃掉
    int   dir   = -1;       // -1 向左  +1 向右
    float baseY = 0.0f;     // 飞行怪的原高度
    float t     = 0.0f;     // 累计时间（算正弦用）
    bool  alive = true;
};

// ---- 三、地图对象 ----
//  一张地图从载入到销毁只做一件事：回答"这一格是什么"，
//  外加维护宝石、敌人这两张实体表。
class GameMap {
public:
    GameMap();

    // 载入
    //   path 为空或文件不存在时自动退回内置地图，并把原因写进 err
    //   返回 false 表示"连内置地图都用不了"，这种情况只有内置图被改坏才会发生
    bool Load(const std::string& path, std::string& err);
    bool LoadBuiltIn(std::string& err);

    // ---- 查询：给物理和渲染用 ----
    const TileMapView& View() const { return view_; }   // 直接喂给 B 的 Step/MoveX
    char TileAt(int x, int y) const;                    // 越界一律 '#'（当墙）
    bool IsSolid(int x, int y) const;                   // 是不是墙
    bool IsOneWay(int x, int y) const;                  // 是不是单向平台

    int Width() const { return w_; }
    int Height() const { return h_; }
    int SpawnX() const { return spawnX_; }
    int SpawnY() const { return spawnY_; }

    // ---- 宝石 ----
    int  GemTotal() const { return (int)gems_.size(); }
    int  GemLeft() const;
    const ClassicGem& GemAt(int i) const { return gems_[i]; }
    // 玩家盒子盖住哪颗宝石就吃掉哪颗，返回这一帧吃到的数量
    int  CollectGems(float x, float y, float w, float h);

    // ---- 敌人 ----
    int    EnemyTotal() const { return (int)enemies_.size(); }
    ClassicEnemy& EnemyAt(int i) { return enemies_[i]; }
    const ClassicEnemy& EnemyAt(int i) const { return enemies_[i]; }
    void   UpdateEnemies(float dt, float gravitySpeed = 4.0f);

    // ---- 出口 ----
    int  ExitCount() const { return exitCount_; }
    // 玩家盒子是否踩到 E，且宝石已经吃完（没吃完时出口不认）
    bool AtExit(float x, float y, float w, float h) const;

private:
    // 从"18 行字符串"造地图：先校验，再抽实体
    bool FillFromLines(const std::vector<std::string>& lines, std::string& err);
    void BuildView();

    int  w_ = 0, h_ = 0;

    // 运行时地形：实体已经抽走，只剩 # = . E
    // 多留 1 字节给 '\0'，这样转成 const char* 交给 TileMapView 时是合法的 C 字符串
    char grid_[MAP_H][MAP_W + 1];

    // TileMapView 要的是 const char* const*，所以额外存一张指针表
    std::vector<const char*> rowPtrs_;
    TileMapView view_;

    std::vector<ClassicGem>   gems_;
    std::vector<ClassicEnemy> enemies_;

    int spawnX_ = 2, spawnY_ = 15;
    int exitCount_ = 0;
};

// ---- 四、整合入口：把地图 + 玩家 + 物理 + 渲染拼成一个能玩的循环 ----
//  由 main.cpp 的菜单第 1 项调用。
//  返回 0 表示正常退出（通关或按 Q）。
int RunClassicGame(const std::string& levelPath);

#endif // GAME_MAP_H
