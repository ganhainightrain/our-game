// 由王梓秋在ai辅助下完成。
#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>

#include "editor.h"
#include "classic_editor.h"
#include "map.h"
#include "level.h"
#include "player.h"
#include "replay.h"

#include <cstdio>
#include <string>
#include <vector>

using namespace std;

static int g_pass = 0;
static int g_fail = 0;

static void Check(bool ok, const string& what)
{
    if (ok) { ++g_pass; printf("  [通过] %s\n", what.c_str()); }
    else    { ++g_fail; printf("  [失败] %s   <<<<<<\n", what.c_str()); }
}

static void Section(const char* name)
{
    printf("\n===== %s =====\n", name);
}

static vector<string> BlankLevel()
{
    vector<string> v(LEVEL_H, string(LEVEL_W, '.'));

    for (int x = 0; x < LEVEL_W; ++x) { v[0][x] = '#'; v[LEVEL_H - 1][x] = '#'; }
    for (int y = 0; y < LEVEL_H; ++y) { v[y][0] = '#'; v[y][LEVEL_W - 1] = '#'; }

    v[16][4] = '#';
    v[15][4] = '@';
    v[10][40] = 'E';
    v[8][20] = 'o';
    v[6][30] = 'f';
    v[14][60] = 'g';
    return v;
}

static bool HasMsg(const vector<LevelError>& errs, const string& needle)
{
    for (size_t i = 0; i < errs.size(); ++i)
        if (errs[i].msg.find(needle) != string::npos) return true;
    return false;
}

static const LevelError* FindAt(const vector<LevelError>& errs, int line, int col)
{
    for (size_t i = 0; i < errs.size(); ++i)
        if (errs[i].line == line && errs[i].col == col) return &errs[i];
    return 0;
}

static void TestLevel()
{
    Section("模块一 关卡校验");

    LevelChecker checker(LEVEL_W, LEVEL_H);

    {
        vector<LevelError> errs;
        checker.Check(BlankLevel(), errs);
        Check(errs.empty(), "合法地图不应有任何错误或警告");
    }

    {
        vector<string> v = BlankLevel();
        v[15][4] = '.';
        vector<LevelError> errs;
        checker.Check(v, errs);
        Check(CountFatal(errs) > 0 && HasMsg(errs, "找不到出生点"), "缺 '@' 要报致命错误");
    }

    {
        vector<string> v = BlankLevel();
        v[15][10] = '@';
        vector<LevelError> errs;
        checker.Check(v, errs);
        Check(HasMsg(errs, "只能有 1 个"), "两个 '@' 要报错");
    }

    {
        vector<string> v = BlankLevel();
        v[3].pop_back();
        vector<LevelError> errs;
        checker.Check(v, errs);
        const LevelError* e = FindAt(errs, 4, 0);
        Check(e && e->msg.find("82 个字符") != string::npos, "行宽错要报错，并写出实际是 82 个字符");
    }

    {
        vector<string> v = BlankLevel();
        v[5][10] = 'x';
        vector<LevelError> errs;
        checker.Check(v, errs);
        const LevelError* e = FindAt(errs, 6, 11);
        Check(e != 0, "非法字符要能定位到第 6 行第 11 列");
        Check(HasMsg(errs, "不认识的字符"), "错误信息要说明是不认识的字符");
    }

    {
        vector<string> v = BlankLevel();
        v.pop_back();
        vector<LevelError> errs;
        checker.Check(v, errs);
        Check(HasMsg(errs, "总行数不对"), "17 行要报错");
    }

    {
        vector<string> v = BlankLevel();
        v[16][4] = '.';
        vector<LevelError> errs;
        checker.Check(v, errs);
        bool warn = false;
        for (size_t i = 0; i < errs.size(); ++i)
            if (!errs[i].fatal && errs[i].msg.find("掉下去") != string::npos) warn = true;
        Check(warn && CountFatal(errs) == 0, "出生点悬空应该是警告（能跑，但有坑）");
    }

    {
        vector<string> v = BlankLevel();
        v[5][0] = '.';
        vector<LevelError> errs;
        checker.Check(v, errs);
        Check(CountFatal(errs) > 0, "边界墙有缺口要报致命错误");
    }

    {
        vector<string> v = BlankLevel();
        v[10][40] = '.';
        vector<LevelError> errs;
        checker.Check(v, errs);
        bool warn = false;
        for (size_t i = 0; i < errs.size(); ++i)
            if (!errs[i].fatal && errs[i].msg.find("出口") != string::npos) warn = true;
        Check(warn && CountFatal(errs) == 0, "没有出口应该是警告");
    }

    {
        vector<string> v = BlankLevel();
        int placed = 0;
        for (int y = 2; y < LEVEL_H - 2 && placed < LEVEL_MAX_GEMS + 1; ++y)
            for (int x = 2; x < LEVEL_W - 2 && placed < LEVEL_MAX_GEMS + 1; ++x)
            {
                if (v[y][x] != '.') continue;
                v[y][x] = 'o';
                ++placed;
            }
        vector<LevelError> errs;
        checker.Check(v, errs);
        bool warn = false;
        for (size_t i = 0; i < errs.size(); ++i)
            if (!errs[i].fatal && errs[i].msg.find("宝石") != string::npos) warn = true;
        Check(warn, "宝石超过 32 颗要给警告（多出来的会被丢弃）");
    }

    {
        vector<string> v = BlankLevel();

        v[8][20] = '.';
        v[6][30] = '.';
        v[14][60] = '.';

        vector<LevelError> errs;
        checker.Check(v, errs);

        LevelData lv;
        lv.w = LEVEL_W;
        lv.h = LEVEL_H;
        lv.rows = v;
        lv.spawnX = 4;
        lv.spawnY = 15;
        lv.gems.push_back({ 20, 8 });
        LevelEnemy e;
        e.kind = 'g'; e.x = 60; e.y = 14;
        lv.enemies.push_back(e);

        string err;
        bool saved = LevelLoader::Save(lv, "_t_level.txt", err);
        Check(saved, "写地图文件成功");

        LevelLoader loader(LEVEL_W, LEVEL_H);
        LevelData back;
        vector<LevelError> errs2;
        bool loaded = loader.Load("_t_level.txt", back, errs2);
        Check(loaded, "读回地图成功");
        Check(loaded && back.gems.size() == 1, "读回后宝石数量一致");
        Check(loaded && back.enemies.size() == 1 && back.enemies[0].kind == 'g', "读回后敌人种类一致");
        Check(loaded && back.spawnX == 4 && back.spawnY == 15, "读回后出生点一致");
        Check(loaded && !back.rows[8].empty() && back.rows[8][20] == '.', "地形里不该再留着 'o'");
    }

    {
        LevelData d;
        d.w = 10; d.h = 5;
        d.rows.assign(5, string(10, '.'));
        Check(d.at(-1, 0) == '#' && d.at(0, -1) == '#' &&
              d.at(10, 0) == '#' && d.at(0, 5) == '#', "越界访问一律返回 '#'（当墙处理）");
    }
}

static void TestRegression()
{
    Section("回归测试：关卡加载与编辑");
    {
        auto rows = BlankLevel();
        for (int y = 1; y <= 5; ++y)
            for (int x = 1; x < LEVEL_W - 1; ++x)
                rows[y][x] = y <= 3 ? 'o' : 'g';
        const char* file = "_t_regression_level.txt";
        FILE* f = fopen(file, "wb");
        Check(f != nullptr, "创建超限地图");
        if (f)
        {
            fputs("\xEF\xBB\xBF", f);
            for (const auto& row : rows) fprintf(f, "%s\n", row.c_str());
            fclose(f);
            LevelData lv;
            vector<LevelError> errors;
            bool ok = LevelLoader(LEVEL_W, LEVEL_H).Load(file, lv, errors);
            Check(ok, "UTF-8 BOM 地图能正常加载");
            Check(ok && lv.gems.size() == LEVEL_MAX_GEMS &&
                  lv.enemies.size() == LEVEL_MAX_ENEMIES, "超限实体按警告实际截断");
            Check(ok && CountFatal(errors) == 0 && !errors.empty(), "超限地图仍给出警告");
            Check(ok && lv.at(80, 3) == '.' && lv.at(80, 5) == '.', "被丢弃的实体还原为空地");
            remove(file);
        }
    }
    {
        LevelEditor ed;
        Check(!ed.PutGem(0, 0) && !ed.PutEnemy(0, 0, 'g'), "墙上不能放置实体");
        Check(!ed.PutGem(ed.Data().spawnX, ed.Data().spawnY), "不能覆盖出生点");
        Check(ed.PutGem(7, 3) && !ed.PutEnemy(7, 3, 'g') &&
              !ed.SetSpawn(7, 3) && !ed.ToggleExit(7, 3), "宝石不被其他实体覆盖");
        Check(ed.PutEnemy(8, 3, 'g') && !ed.PutGem(8, 3), "敌人不被宝石覆盖");
        Check(ed.ToggleExit(9, 3) && !ed.PutGem(9, 3) &&
              !ed.PutEnemy(9, 3, 'f') && !ed.SetSpawn(9, 3), "出口不被实体覆盖");
        Check(ed.SetSpawn(6, 10), "可以移动出生点到空地");
        ed.SetTile(6, 10, '#');
        Check(ed.TileAt(6, 10) == '.', "不允许把出生点改成墙");
        ed.SetTile(7, 3, '=');
        Check(ed.GemCount() == 0 && ed.TileAt(7, 3) == '=', "修改地形后不存在隐藏宝石");
        ed.SetTile(0, 5, '.');
        string err;
        Check(!ed.SaveTo("_t_regression_invalid.txt", err), "无效地图无法保存");
    }
}

static void TestEditingAndClassic()
{
    Section("编辑器与经典模式");
    LevelEditor ed;
    Check(!ed.Paint(0,3,'.') && !ed.Paint(2,LEVEL_H-2,'#'), "保护边界和出生点");
    Check(!ed.Paint(2,LEVEL_H-3,'#') && !ed.Paint(8,1,'@'), "出生点上方预留角色空间");
    ed.Paint(5,4,'#');
    ed.Paint(6,4,'#',true);
    Check(ed.Undo() && ed.TileAt(5,4)=='.' && ed.TileAt(6,4)=='.', "一次拖画整体撤销");
    Check(ed.Redo() && ed.TileAt(5,4)=='#' && ed.TileAt(6,4)=='#', "重做整次拖画");
    ed.Undo();
    ed.Paint(6,4,'o');
    Check(!ed.Redo() && ed.GemCount()==1, "新操作清除重做记录");
    Check(ed.Paint(6,4,'.') && ed.GemCount()==0 && ed.Undo() && ed.GemCount()==1, "擦除后恢复宝石");
    Check(ed.Paint(7,3,'E') && ed.Data().exitCount==1 && ed.Paint(7,3,'.') &&
          ed.Data().exitCount==0, "出口数量跟随画笔变化");

    GameMap map;
    string err;
    const bool ok = map.LoadBuiltIn(err);
    Check(ok && map.GemTotal()==6 && map.ExitCount()==1, "经典地图独立载入");
    if (!ok) return;
    Check(!map.AtExit(80,15,1,1), "宝石未集齐时出口保持关闭");
    Player player;
    player.Reset(static_cast<float>(map.SpawnX()),map.SpawnY()+1.0f-PLAYER_H);
    const int jumps[] = {6,12,18,25,62};
    size_t next = 0;
    bool hit = false, won = false;
    for (int i=0; i<480 && !won; ++i) {
        Input in;
        in.right = in.jumpHeld = true;
        const Body& b = player.body;
        if (next < std::size(jumps) && b.onGround && b.x >= jumps[next]) {
            in.jumpPressed = true;
            ++next;
        }
        player.Update(in,map.View(),STEP);
        map.UpdateEnemies(STEP);
        map.CollectGems(b.x,b.y,b.w,b.h);
        for (int n=0; n<map.EnemyTotal(); ++n) {
            const auto& e = map.EnemyAt(n);
            if (e.alive && AabbOverlap(b.x,b.y,b.w,b.h,e.x+0.1f,e.y+0.1f,0.8f,0.8f)) hit = true;
        }
        won = map.AtExit(b.x,b.y,b.w,b.h);
    }
    Check(!hit && won && map.GemLeft()==0, "不使用 GM，跳跃避敌并收齐六颗宝石通关");
    Check(map.LoadBuiltIn(err) && map.GemLeft()==6 && !map.AtExit(80,15,1,1), "重开后恢复宝石和出口");
}

static void TestReplay()
{
    Section("模块二 录制回放");

    Replay rec(60);

    for (int i = 0; i < 1200; ++i)
    {
        Input in{};
        if (i < 600) in.left = true;
        if (i >= 600) in.right = true;
        rec.Record(in);
    }
    Check(rec.FrameCount() == 1200, "录到 1200 帧");
    Check(rec.Seconds() > 19.9f && rec.Seconds() < 20.1f, "时长 20 秒");

    {
        Input in{};
        in.jumpPressed = true;
        unsigned char m = ReplayFrame::Pack(in);
        Check(m == 8, "jumpPressed 被打包成 8（bit3）");

        Input back = ReplayFrame::Unpack(m);
        Check(back.jumpPressed && !back.left && !back.right, "解包还原 jumpPressed");
    }

    {
        string err;
        Check(rec.Save("_t_replay.txt", err), "回放存盘成功");

        Replay back(60);
        Check(back.Load("_t_replay.txt", err), "回放读回成功");
        Check(back.FrameCount() == rec.FrameCount(), "读回后帧数一致");

        bool same = true;
        for (size_t i = 0; i < rec.FrameCount() && i < back.FrameCount(); ++i)
            if (rec.MaskAt(i) != back.MaskAt(i)) { same = false; break; }
        Check(same, "每一帧的输入完全一致");
    }

    {
        FILE* f = fopen("_t_replay.txt", "rb");
        int lines = 0;
        if (f)
        {
            int c;
            while ((c = fgetc(f)) != EOF) if (c == '\n') ++lines;
            fclose(f);
        }
        Check(lines > 0 && lines < 30, "行程编码有效：1200 帧压成不到 30 行");
        printf("  （1200 帧压成了 %d 行）\n", lines);
    }

    {
        Input in = rec.At(999999);
        Check(!in.left && !in.right && !in.jumpPressed, "越界取帧返回空输入，不崩");
    }

    {
        FILE* f = fopen("_t_bad.txt", "wb");
        if (f) { fputs("# 坏文件\n1 999\n", f); fclose(f); }

        Replay bad(60);
        string err;
        bool ok = bad.Load("_t_bad.txt", err);
        Check(!ok, "掩码越界的回放文件必须被拒绝");
        Check(err.find("掩码") != string::npos, "拒绝时要说明是哪一行、什么原因");
    }
}

static void TestEditor()
{
    Section("模块三 关卡编辑器");

    {
        LevelEditor ed;
        Check(ed.TileAt(0, 0) == '#' && ed.TileAt(LEVEL_W - 1, LEVEL_H - 1) == '#', "新编辑器四周是墙");
        Check(ed.TileAt(10, 9) == '.', "新编辑器中间是空气");
    }

    {
        LevelEditor ed;
        string err;
        bool ok = ed.LoadFrom("data\\level1.txt", err);
        Check(ok, string("读入真实关卡 data\\level1.txt（") + err + "）");
        if (ok)
        {
            Check(ed.Data().w == LEVEL_W && ed.Data().h == LEVEL_H, "读入后尺寸是 83 x 18");
            Check(ed.GemCount() > 0, "读入后宝石数大于 0");
            Check(CountFatal(ed.Validate()) == 0, "真实关卡能通过校验（没有致命错误）");
        }
    }

    {
        LevelEditor ed;
        ed.SetTile(10, 5, '#');
        Check(ed.TileAt(10, 5) == '#', "SetTile 能放下墙");
        ed.SetTile(10, 5, '.');
        Check(ed.TileAt(10, 5) == '.', "SetTile 能挖成空气");
        ed.SetTile(10, 5, 'o');
        Check(ed.TileAt(10, 5) == '.', "SetTile 不接受非地形字符（'o' 被忽略）");
    }

    {
        LevelEditor ed;
        int before = ed.GemCount();
        Check(ed.PutGem(7, 3), "PutGem 放一颗宝石");
        Check(ed.GemCount() == before + 1, "放完后计数 +1");
        Check(!ed.PutGem(7, 3), "同一格放第二颗宝石要被拒绝");

        LevelEditor full;
        int n = 0;
        for (int y = 2; y < 8 && n < LEVEL_MAX_GEMS; ++y)
            for (int x = 2; x < LEVEL_W - 2 && n < LEVEL_MAX_GEMS; ++x, ++n)
                full.PutGem(x, y);
        Check(full.GemCount() == LEVEL_MAX_GEMS, "宝石能放到上限 32 颗");
        Check(!full.PutGem(5, 10), "超过 32 颗要继续拒绝");
    }

    {
        LevelEditor ed;
        Check(!ed.PutEnemy(5, 5, 'z'), "非法的敌人种类 'z' 要被拒绝");
        Check(ed.PutEnemy(5, 5, 'g'), "放一个巡逻怪");
        Check(ed.EnemyCount() == 1, "敌人计数 +1");
    }

    {
        LevelEditor ed;
        ed.PutGem(9, 9);
        Check(ed.RemoveEntityAt(9, 9), "能删掉光标下的宝石");
        Check(ed.GemCount() == 0, "删完计数归零");
        Check(!ed.RemoveEntityAt(9, 9), "空格子上删除返回 false");
    }

    {
        LevelEditor ed;
        bool first = ed.ToggleExit(20, 5);
        Check(first && ed.TileAt(20, 5) == 'E', "ToggleExit 第一次把这格设成出口");
        bool second = ed.ToggleExit(20, 5);
        Check(!second && ed.TileAt(20, 5) != 'E', "ToggleExit 第二次取消出口");

        ed.SetSpawn(12, 10);
        Check(ed.Data().spawnX == 12 && ed.Data().spawnY == 10, "SetSpawn 能挪动出生点");
    }

    {
        LevelEditor ed;
        ed.SetTile(0, 5, '.');
        Check(CountFatal(ed.Validate()) > 0, "挖开边界墙后校验要报致命错误");

        LevelEditor ok2;
        Check(CountFatal(ok2.Validate()) == 0, "没动过的空图校验应该通过");
    }

    {
        LevelEditor ed;
        ed.PutGem(30, 3);
        ed.PutEnemy(40, 3, 'f');
        ed.SetSpawn(6, 10);
        ed.SetTile(6, 11, '#');

        string err;
        bool saved = ed.SaveTo("_t_edit.txt", err);
        Check(saved, string("编辑器存盘成功（") + err + "）");

        LevelEditor back;
        string err2;
        bool loaded = back.LoadFrom("_t_edit.txt", err2);
        Check(loaded && back.GemCount() == ed.GemCount() &&
              back.EnemyCount() == ed.EnemyCount() &&
              back.Data().spawnX == ed.Data().spawnX, "存盘再读回：宝石/敌人/出生点都对得上");
    }
}

int main()
{
    SetConsoleOutputCP(65001);
    printf("终端骑士 —— D 部分自测\n");

    TestLevel();
    TestReplay();
    TestEditor();
    TestRegression();
    TestEditingAndClassic();

    // 两个同名类在同一个程序中分别读写各自的关卡。
    Classic::LevelEditor classic;
    LevelEditor modern;
    string err;
    Check(classic.LoadFrom("data/classic.txt",err) && modern.LoadFrom("data/level1.txt",err),
          "两个编辑器同时载入各自的地图");
    const int oldCount = modern.GemCount();
    const char* copy = "tests/bin/classic-copy.txt";
    GameMap game;
    Check(classic.SaveTo(copy,err) && game.Load(copy,err) &&
          game.GemTotal()==classic.GemCount() && game.SpawnX()==classic.Data().spawnX &&
          game.SpawnY()==classic.Data().spawnY && game.EnemyTotal()==classic.EnemyCount(),
          "原版保存的地图可由经典模式读取");
    Check(modern.GemCount()==oldCount && !modern.Dirty(), "原版保存不影响新版草稿");
    remove(copy);

    printf("\n===== 结果：通过 %d 项，失败 %d 项 =====\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
