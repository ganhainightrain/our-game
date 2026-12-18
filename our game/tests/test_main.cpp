// 由王梓秋在ai辅助下完成。
#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>

#include "editor.h"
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

    printf("\n===== 结果：通过 %d 项，失败 %d 项 =====\n", g_pass, g_fail);
    return g_fail == 0 ? 0 : 1;
}
