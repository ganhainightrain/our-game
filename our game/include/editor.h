// =====================================================================
//  editor.h —— 关卡编辑器（D 部分 · 模块三）
//
//  【负责人】D
//  【模块】  关卡编辑器
//  【对接】  A 的 map.cpp  —— 读写同一份 data\level1.txt
//            B 的 physics.h —— 地形字符的含义（# = 实心，= 单向）
//            D 的 level.h   —— 复用 LevelData / LevelChecker / LevelLoader
//
//  解决的问题：地图是手敲的 83 列 × 18 行字符。想在第 7 行第 40 列加一块砖，
//  得先用眼睛数到第 40 个字符——数错一次，整行崩。本模块把"改地图"变成
//  "挪光标 + 摁键"：方向键移动，字母键刷格子，F5 立刻校验，F6 存盘。
//
//  设计要点：编辑器只操作 LevelData，不认识玩家、不认识物理、不认识游戏循环。
//  所以它既能被 main 调用，也能被测试直接驱动（不需要键盘）。
// =====================================================================
#ifndef EDITOR_APP_H
#define EDITOR_APP_H

#include <string>
#include <vector>

#include "level.h"

// ---------------------------------------------------------------------
//  LevelEditor：交互式编辑器 + 一组"无界面操作"
//
//  为什么把两种接口放在同一个类里？
//    · 交互模式（Run）  —— 给人用：画界面、读键盘、实时校验
//    · 无界面接口（SetTile / PutGem / Validate …）—— 给测试和脚本用
//  两者操作的是同一份数据，所以测试验过的逻辑，等于验过了手动编辑的逻辑。
//  这是"把界面和逻辑分开"的最小代价做法：逻辑不依赖键盘，键盘只负责转发。
// ---------------------------------------------------------------------
class LevelEditor
{
public:
    LevelEditor(int w = LEVEL_W, int h = LEVEL_H);

    // ---- 交互模式：返回 0 表示正常退出 ----
    int Run(const std::string& path);

    // ---- 无界面接口（测试、脚本、将来接图形界面都走这里）----
    bool LoadFrom(const std::string& path, std::string& err);
    bool SaveTo(const std::string& path, std::string& err);

    void SetTile(int x, int y, char c);          // 刷地形：'#' '=' '.' 'E'
    bool PutGem(int x, int y);                   // 放宝石（超上限返回 false）
    bool PutEnemy(int x, int y, char kind);      // 放敌人：'g' 巡逻 'f' 飞行
    bool RemoveEntityAt(int x, int y);           // 删掉这一格上的宝石/敌人
    void SetSpawn(int x, int y);                 // 把出生点挪到这一格
    bool ToggleExit(int x, int y);               // 这一格是出口就取消，不是就设为出口

    char TileAt(int x, int y) const;             // 地形字符（不含实体）
    int  GemCount() const;
    int  EnemyCount() const;
    bool Dirty() const { return dirty_; }        // 有没有未保存的改动
    const LevelData& Data() const { return lv_; }

    // 把当前编辑结果拼回"一整关文本"再校验——和存盘走同一条路，不会出现
    // "校验通过但存下去是坏的"这种事
    std::vector<LevelError> Validate() const;

private:
    // ---- 界面部分 ----
    void Render() const;                         // 整屏重画（含光标反色）
    void PrintStatus() const;                    // 底部状态行
    bool HandleKey(int key);                     // 返回 false = 退出
    static int ReadKey();                        // 读一个键（方向键会返回约定值）
    void ClampCursor();

    // ---- 数据部分 ----
    std::vector<std::string> ComposeRows() const; // 地形 + 实体 = 完整 18 行
    void RemoveEntitiesAt(int x, int y);          // 内部用：清掉某格上的实体

    LevelData   lv_;
    std::string path_;
    int         cx_ = 0;            // 光标列
    int         cy_ = 0;            // 光标行
    std::string msg_;               // 状态行上显示的一句话
    bool        dirty_ = false;
    bool        showHelp_ = false;  // 按 h 切换的按键说明面板
};

#endif // EDITOR_APP_H
