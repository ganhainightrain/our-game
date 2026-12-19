// 由王梓秋完成。
#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS
#include "editor.h"

#include <windows.h>
#include <algorithm>
#include <utility>
#include <cstdio>
#include <sstream>

using namespace std;

namespace {
const int KEY_UP    = -1;
const int KEY_DOWN  = -2;
const int KEY_LEFT  = -3;
const int KEY_RIGHT = -4;
const int KEY_F5    = -5;
const int KEY_F6    = -6;
const int KEY_DEL   = -7;
const int KEY_F7    = -8;
const char brushes[] = "#=.ogf@E";
const int brushWidths[] = {7,9,9,9,11,11,11,9};
const char* brushNames[] = {"墙", "平台", "橡皮", "宝石", "巡逻怪", "飞行怪", "出生点", "出口"};

string PathToUtf8(const string& path)
{
    if (path.empty()) return path;
    const int len = static_cast<int>(path.size());
    const int wideLen = MultiByteToWideChar(CP_ACP, 0, path.data(), len, nullptr, 0);
    if (wideLen <= 0) return path;
    wstring wide(wideLen, L'\0');
    MultiByteToWideChar(CP_ACP, 0, path.data(), len, wide.data(), wideLen);
    const int utf8Len = WideCharToMultiByte(CP_UTF8, 0, wide.data(), wideLen, nullptr, 0, nullptr, nullptr);
    if (utf8Len <= 0) return path;
    string utf8(utf8Len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), wideLen, utf8.data(), utf8Len, nullptr, nullptr);
    return utf8;
}
}
//构造函数
LevelEditor::LevelEditor(int w, int h)
{
    lv_.w = w;
    lv_.h = h;
    lv_.rows.assign(h, string(w, '.'));//创建全是"."的地图
    for (int x = 0; x < w; ++x) { lv_.rows[0][x] = '#'; lv_.rows[h - 1][x] = '#'; }//加一圈墙（上下）
    for (int y = 0; y < h; ++y) { lv_.rows[y][0] = '#'; lv_.rows[y][w - 1] = '#'; }//加一圈墙（左右）
    lv_.spawnX = 2;//设置初始出身点
    lv_.spawnY = h - 2;
    cx_ = lv_.spawnX;
    cy_ = lv_.spawnY;
}

//AI
int LevelEditor::Run(const string& path, Preview play)
{
    path_ = path;
    preview_ = play;
    string err;
    if (!LoadFrom(path, err)) {
        if (GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES) {
            printf("无法安全打开关卡，原文件保持不变。\n%s\n", err.c_str());
            return 1;
        }
        dirty_ = true;
        msg_ = "新关卡，请放置出口 E";
    } else msg_ = "已载入地图，按 H 查看操作说明";

    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD inMode = 0, outMode = 0;
    if (!GetConsoleMode(input, &inMode) || !GetConsoleMode(output, &outMode)) return 1;
    const UINT oldCp = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleMode(output, (outMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) & ~ENABLE_WRAP_AT_EOL_OUTPUT);
    SetConsoleMode(input, (inMode | ENABLE_EXTENDED_FLAGS | ENABLE_MOUSE_INPUT | ENABLE_WINDOW_INPUT)
                          & ~(ENABLE_QUICK_EDIT_MODE | ENABLE_VIRTUAL_TERMINAL_INPUT |
                              ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT));
    printf("\x1b[2J\x1b[H\x1b[?25l");
    fflush(stdout);
    bool running = true, dragging = false, redraw = true;
    bool quitHeld = false;
    int lastX = -1, lastY = -1;
    while (running) {
        if (redraw) { UpdateView(); Render(); redraw = false; }
        INPUT_RECORD event{};
        DWORD n = 0;
        if (!ReadConsoleInputW(input, &event, 1, &n)) break;
        if (event.EventType == WINDOW_BUFFER_SIZE_EVENT) {
            printf("\x1b[2J");
            fflush(stdout);
            redraw = true;
        } else if (event.EventType == KEY_EVENT) {
            const auto& k = event.Event.KeyEvent;
            const int vk = k.wVirtualKeyCode;
            if (!k.bKeyDown) {
                if (vk == 'Q' || vk == VK_ESCAPE) quitHeld = false;
                continue;
            }
            if (vk == 'Q' || vk == VK_ESCAPE) {
                if (quitHeld) continue;
                quitHeld = true;
            }
            int key = k.uChar.UnicodeChar;
            switch (vk) {
            case VK_LEFT: key = KEY_LEFT; break;
            case VK_RIGHT: key = KEY_RIGHT; break;
            case VK_UP: key = KEY_UP; break;
            case VK_DOWN: key = KEY_DOWN; break;
            case VK_DELETE: case VK_BACK: key = KEY_DEL; break;
            case VK_F5: key = KEY_F5; break;
            case VK_F6: key = KEY_F6; break;
            case VK_F7: key = KEY_F7; break;
            case VK_ESCAPE: key = 'q'; break;
            default: if (!key) continue;
            }
            if (key >= 'A' && key <= 'Z') key += 'a' - 'A';
            const int repeat = key <= KEY_UP && key >= KEY_RIGHT ? k.wRepeatCount : 1;
            for (int i=0; i<repeat && running; ++i) running = HandleKey(key);
            redraw = true;
        } else if (event.EventType == MOUSE_EVENT && !showHelp_) {
            const auto& mouse = event.Event.MouseEvent;
            const DWORD buttons = mouse.dwButtonState;
            if (!(buttons & (FROM_LEFT_1ST_BUTTON_PRESSED | RIGHTMOST_BUTTON_PRESSED))) {
                dragging = false;
                continue;
            }
            CONSOLE_SCREEN_BUFFER_INFO info{};
            if (!GetConsoleScreenBufferInfo(output, &info)) continue;
            int x = mouse.dwMousePosition.X - info.srWindow.Left;
            int y = mouse.dwMousePosition.Y - info.srWindow.Top - 2;
            if (y == -1 && mouse.dwEventFlags == 0 && (buttons & FROM_LEFT_1ST_BUTTON_PRESSED)) {
                for (int i=0; i<8; ++i) {
                    x -= brushWidths[i];
                    if (x < 0) { HandleKey('1'+i); break; }
                }
                redraw = true;
                continue;
            }
            if (x < 0 || x >= width_ || y < 0 || y >= height_) continue;
            x += left_; y += top_;
            if (dragging && x == lastX && y == lastY) continue;
            confirmQuit_ = false;
            cx_ = x; cy_ = y;
            const char tool = (buttons & RIGHTMOST_BUTTON_PRESSED) ? '.' : brush_;
            const int steps = dragging ? max(abs(x-lastX), abs(y-lastY)) : 1;
            for (int i=1; i<=steps; ++i) {
                const int tx = dragging ? lastX + (x-lastX)*i/steps : x;
                const int ty = dragging ? lastY + (y-lastY)*i/steps : y;
                if (Paint(tx, ty, tool, dragging)) dragging = true;
            }
            lastX = x; lastY = y;
            redraw = true;
        }
    }
    printf("\x1b[0m\x1b[2J\x1b[H\x1b[?25h");
    fflush(stdout);
    SetConsoleMode(input, inMode);
    SetConsoleMode(output, outMode);
    SetConsoleOutputCP(oldCp);
    return 0;
}

bool LevelEditor::Paint(int x, int y, char brush, bool joinStroke)
{
    if (x <= 0 || y <= 0 || x >= lv_.w-1 || y >= lv_.h-1) {
        msg_ = "边界墙已锁定";
        return false;
    }
    const bool spawn = x == lv_.spawnX && y == lv_.spawnY;
    if (spawn && brush != '@') { msg_ = "请先移动出生点"; return false; }
    if ((brush == '@' && TileAt(x,y-1) == '#') ||
        (brush == '#' && x == lv_.spawnX && y+1 == lv_.spawnY)) {
        msg_ = "角色身高接近两格，请在出生点上方留出一格空间";
        return false;
    }
    LevelData before = lv_;
    const bool wasDirty = dirty_;
    bool ok = true;
    switch (brush) {
    case '.': RemoveEntityAt(x,y); SetTile(x,y,'.'); break;
    case '#': case '=': SetTile(x,y,brush); break;
    case 'o': ok = PutGem(x,y); break;
    case 'g': case 'f': ok = PutEnemy(x,y,brush); break;
    case '@': ok = SetSpawn(x,y); break;
    case 'E': ok = TileAt(x,y) == 'E' || ToggleExit(x,y); break;
    default: return false;
    }
    if (!ok) { msg_ = "该格已占用或数量已满，请先用橡皮清空"; return false; }
    if (before.rows == lv_.rows && before.gems.size() == lv_.gems.size() &&
        before.enemies.size() == lv_.enemies.size() &&
        before.spawnX == lv_.spawnX && before.spawnY == lv_.spawnY) {
        dirty_ = wasDirty;
        return false;
    }
    if (!joinStroke || undo_.empty()) {
        if (undo_.size() >= 100) undo_.erase(undo_.begin());
        undo_.push_back(std::move(before));
    }
    redo_.clear();
    dirty_ = ComposeRows() != saved_;
    msg_ = "已修改   Z 撤销   Y 重做";
    return true;
}

void LevelEditor::Restore(vector<LevelData>& from, vector<LevelData>& to) {
    to.push_back(std::move(lv_));
    lv_ = std::move(from.back());
    from.pop_back();
    dirty_ = ComposeRows() != saved_;
}

bool LevelEditor::Undo() {
    if (undo_.empty()) return false;
    Restore(undo_,redo_);
    return true;
}

bool LevelEditor::Redo() {
    if (redo_.empty()) return false;
    Restore(redo_,undo_);
    return true;
}

bool LevelEditor::HandleKey(int key)
{
    if (key != 'q') confirmQuit_ = false;
    if (showHelp_) { showHelp_ = false; msg_.clear(); return true; }
    if (key >= '1' && key <= '8') {
        brush_ = brushes[key-'1'];
        msg_ = "按空格落笔，或在地图上用鼠标左键绘制";
        return true;
    }
    if (key >= KEY_RIGHT && key <= KEY_UP) {
        cx_ += (key == KEY_RIGHT) - (key == KEY_LEFT);
        cy_ += (key == KEY_DOWN) - (key == KEY_UP);
        ClampCursor();
        if (continuous_) Paint(cx_,cy_,brush_);
        return true;
    }
    switch (key) {
    case 'q':
        if (!dirty_ || confirmQuit_) return false;
        confirmQuit_ = true;
        msg_ = "尚未保存，再按 Q 放弃修改，或按 S 保存";
        break;
    case 'h': case '?': showHelp_ = true; break;
    case 'z': case 26: msg_ = Undo() ? "已撤销" : "没有可撤销的操作"; break;
    case 'y': case 25: msg_ = Redo() ? "已重做" : "没有可重做的操作"; break;
    case 'b': continuous_ = !continuous_; msg_ = continuous_ ? "连画开启，移动时自动落笔" : "连画关闭"; break;
    case ' ': case '\r': Paint(cx_,cy_,brush_); break;
    case 'x': case KEY_DEL: Paint(cx_,cy_,'.'); break;
    case 's': case 19: case KEY_F6: case 'v': case KEY_F5: case KEY_F7: {
        const auto errors = Validate();
        const int nFatal = CountFatal(errors);
        if (nFatal > 0 || key == 'v' || key == KEY_F5) {
            ostringstream os;
            if (errors.empty()) {
                os << "校验通过：这一关可以开跑";
            } else if (nFatal == 0) {
                os << "校验通过，但有 " << errors.size() << " 条警告 —— 第一条：" << errors.front().ToString();
            } else {
                const auto fatal = find_if(errors.begin(), errors.end(),
                                           [](const LevelError& e) { return e.fatal; });
                os << "有 " << nFatal << " 条错误，不能保存 —— 第一条：" << fatal->ToString();
            }
            msg_ = os.str();
            break;
        }
        if (key == KEY_F7) {
            if (!preview_) break;
            if (lv_.w != LEVEL_W || lv_.h != LEVEL_H) { msg_ = "试玩需要 83 x 18 地图"; break; }
            if (!lv_.exitCount) { msg_ = "请先放置出口 E"; break; }
            const int result = preview_(lv_);
            printf("\x1b[2J\x1b[H\x1b[?25l");
            fflush(stdout);
            msg_ = result ? "无法启动试玩" : "已返回编辑器，修改仍保留";
        } else {
            string err;
            msg_ = SaveTo(path_,err) ? "已保存   F7 试玩" : err;
        }
        break;
    }
    default:
        if (key == 'e') key = 'E';
        for (char c : brushes) if (c && key == c) {
            brush_ = c;
            Paint(cx_,cy_,brush_);
            break;
        }
    }
    return true;
}

//把光标限制在地图内
void LevelEditor::ClampCursor()
{
    if (cx_ < 0) cx_ = 0;
    if (cy_ < 0) cy_ = 0;
    if (cx_ >= lv_.w) cx_ = lv_.w - 1;
    if (cy_ >= lv_.h) cy_ = lv_.h - 1;
}
void LevelEditor::UpdateView()
{
    CONSOLE_SCREEN_BUFFER_INFO info{};
    int rows = 25;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &info)) {
        screenWidth_ = info.srWindow.Right - info.srWindow.Left + 1;
        rows = info.srWindow.Bottom - info.srWindow.Top + 1;
    }
    width_ = min(lv_.w, screenWidth_);
    height_ = clamp(rows - 6, 1, lv_.h);
    left_ = clamp(left_, max(0, cx_ - width_ + 1), min(cx_, lv_.w - width_));
    top_ = clamp(top_, max(0, cy_ - height_ + 1), min(cy_, lv_.h - height_));
}

void LevelEditor::Render() const
{
    string out;
    auto row = [&](int y) { out += "\x1b[" + to_string(y+1) + ";1H\x1b[0m\x1b[2K"; };
    row(0);
    out += "\x1b[1;96m地图编辑器  ";
    out += dirty_ ? "\x1b[93m未保存" : "\x1b[92m已保存";
    out += "\x1b[0m   X " + to_string(cx_) + "  Y " + to_string(cy_) +
           "    宝石 " + to_string(GemCount()) + "/32   敌人 " + to_string(EnemyCount()) +
           "/16   出口 " + to_string(lv_.exitCount);
    row(1);
    for (int i=0; i<8; ++i) {
        out += brushes[i] == brush_ ? "\x1b[30;106m" : "\x1b[0;97m";
        out += " " + to_string(i+1) + brushes[i] + " " + brushNames[i] + " ";
    }
    const auto rows = ComposeRows();
    for (int sy=0; sy<height_; ++sy) {
        row(sy+2);
        const int y = sy+top_;
        int previous = -1;
        for (int x=left_; x<left_+width_; ++x) {
            const char ch = rows[y][x];
            int color = 90;
            switch (ch) {
            case '#': color = 37; break;
            case '=': color = 94; break;
            case 'o': color = 93; break;
            case 'g': color = 91; break;
            case 'f': color = 95; break;
            case '@': color = 96; break;
            case 'E': color = 92; break;
            }
            if (x==cx_ && y==cy_) color = 107;
            if (previous != color) {
                out += color == 107 ? "\x1b[30;107m" : "\x1b[0;" + to_string(color) + "m";
                previous = color;
            }
            out += ch;
        }
    }
    row(height_+2);
    out += "方向键移动  空格落笔  B 连画";
    out += continuous_ ? "\x1b[93m开\x1b[0m" : "关";
    out += "  左键绘制  右键擦除  Z 撤销  Y 重做";
    row(height_+3);
    out += "F5 校验   S/F6 保存   F7 试玩   H 帮助   Q 退出";
    row(height_+4);
    out += "\x1b[93m" + msg_.substr(0,msg_.find('\n'));
    row(height_+5);
    out += "\x1b[90m" + PathToUtf8(path_);
    if (showHelp_) {
        const char* help[] = {
            "地图编辑器    按任意键关闭帮助",
            "按 1 至 8 或点击工具栏选笔，空格落笔。方向键移动，B 切换连画。",
            "鼠标左键拖画，右键擦除。一次拖画可以整体撤销。",
            "快捷键  # 墙   = 平台   . 橡皮   o 宝石   g 巡逻怪   f 飞行怪",
            "@ 移动出生点，E 放出口。Del 清空一格，边界墙受保护。",
            "Z 撤销，Y 重做。F5 校验，S 保存，保存前自动备份 .bak。",
            "F7 试玩当前草稿，游戏中按 Q 返回。试玩不会写入地图文件。"
        };
        for (int i=0; i<static_cast<int>(std::size(help)); ++i) {
            row(2+i);
            out += "\x1b[1;97;44m ";
            out += help[i];
            out += " ";
        }
    }
    out += "\x1b[0m";
    DWORD written = 0;
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),out.data(),static_cast<DWORD>(out.size()),&written,nullptr);
}

//从文件加载关卡
bool LevelEditor::LoadFrom(const string& path, string& err)
{
    LevelLoader loader(lv_.w, lv_.h);
    LevelData loaded;
    vector<LevelError> errs;

    if (!loader.Load(path, loaded, errs))
    {
        err = CountFatal(errs) > 0 ? errs[0].ToString() : "读不到关卡文件";
        return false;
    }

    lv_ = loaded;
    saved_ = ComposeRows();
    undo_.clear();
    redo_.clear();
    path_ = path;
    cx_ = lv_.spawnX;
    cy_ = lv_.spawnY;
    dirty_ = false;
    return true;
}
//保存前先备份，AI辅助
bool LevelEditor::SaveTo(const string& path, string& err)
{
    const auto errors = Validate();
    if (CountFatal(errors) > 0) { err = FormatErrors(errors); return false; }
    if (FILE* old = fopen(path.c_str(), "rb"))
    {
        fclose(old);
        string bak = path + ".bak";
        if (!CopyFileA(path.c_str(), bak.c_str(), FALSE)) {
            err = "备份失败，已取消保存，原文件保持不变";
            return false;
        }
    }

    if (!LevelLoader::Save(lv_, path, err)) return false;

    dirty_ = false;
    saved_ = ComposeRows();
    msg_ = "已存盘：" + PathToUtf8(path);
    return true;
}

void LevelEditor::SetTile(int x, int y, char c)
{
    if (x < 0 || y < 0 || x >= lv_.w || y >= lv_.h) return;
    if (c != '#' && c != '=' && c != '.' && c != 'E') return;

    if (c != '.' && x == lv_.spawnX && y == lv_.spawnY) return;
    if (c != '.') RemoveEntitiesAt(x, y);

    lv_.exitCount += (c == 'E') - (lv_.rows[y][x] == 'E');
    lv_.rows[y][x] = c;
    dirty_ = true;
}

bool LevelEditor::CellAvailable(int x, int y) const
{
    if (TileAt(x, y) != '.' || (x == lv_.spawnX && y == lv_.spawnY)) return false;
    for (const auto& gem : lv_.gems)
        if (gem.x == x && gem.y == y) return false;
    for (const auto& enemy : lv_.enemies)
        if (enemy.x == x && enemy.y == y) return false;
    return true;
}

bool LevelEditor::PutGem(int x, int y)
{
    if (!CellAvailable(x, y)) return false;
    if (GemCount() >= LEVEL_MAX_GEMS) return false;

    lv_.gems.push_back({ x, y });
    dirty_ = true;
    return true;
}

bool LevelEditor::PutEnemy(int x, int y, char kind)
{
    if (kind != 'g' && kind != 'f') return false;
    if (!CellAvailable(x, y)) return false;
    if (EnemyCount() >= LEVEL_MAX_ENEMIES) return false;

    lv_.enemies.push_back({ kind, x, y });
    dirty_ = true;
    return true;
}

bool LevelEditor::RemoveEntityAt(int x, int y)
{
    bool removed = false;

    for (size_t i = lv_.gems.size(); i > 0; --i)
        if (lv_.gems[i - 1].x == x && lv_.gems[i - 1].y == y)
        {
            lv_.gems.erase(lv_.gems.begin() + (i - 1));
            removed = true;
        }

    for (size_t i = lv_.enemies.size(); i > 0; --i)
        if (lv_.enemies[i - 1].x == x && lv_.enemies[i - 1].y == y)
        {
            lv_.enemies.erase(lv_.enemies.begin() + (i - 1));
            removed = true;
        }

    if (removed) dirty_ = true;
    return removed;
}

void LevelEditor::RemoveEntitiesAt(int x, int y)
{
    RemoveEntityAt(x, y);
}

bool LevelEditor::SetSpawn(int x, int y)
{
    if (x == lv_.spawnX && y == lv_.spawnY) return true;
    if (!CellAvailable(x, y)) return false;
    lv_.spawnX = x;
    lv_.spawnY = y;
    dirty_ = true;
    return true;
}

bool LevelEditor::ToggleExit(int x, int y)
{
    if (x < 0 || y < 0 || x >= lv_.w || y >= lv_.h) return false;

    bool nowExit = lv_.rows[y][x] != 'E';
    if (nowExit && !CellAvailable(x, y)) return false;
    lv_.exitCount += nowExit ? 1 : -1;
    lv_.rows[y][x] = nowExit ? 'E' : '.';
    dirty_ = true;
    return nowExit;
}

char LevelEditor::TileAt(int x, int y) const
{
    if (x < 0 || y < 0 || x >= lv_.w || y >= lv_.h) return '#';
    if (y >= (int)lv_.rows.size() || x >= (int)lv_.rows[y].size()) return '#';
    return lv_.rows[y][x];
}

int LevelEditor::GemCount() const   { return (int)lv_.gems.size(); }
int LevelEditor::EnemyCount() const { return (int)lv_.enemies.size(); }

vector<string> LevelEditor::ComposeRows() const
{
    vector<string> rows = lv_.rows;

    auto put = [&](int x, int y, char c) {
        if (y < 0 || y >= (int)rows.size()) return;
        if (x < 0 || x >= (int)rows[y].size()) return;
        rows[y][x] = c;
    };

    put(lv_.spawnX, lv_.spawnY, '@');
    for (size_t i = 0; i < lv_.gems.size(); ++i)    put(lv_.gems[i].x, lv_.gems[i].y, 'o');
    for (size_t i = 0; i < lv_.enemies.size(); ++i) put(lv_.enemies[i].x, lv_.enemies[i].y, lv_.enemies[i].kind);

    return rows;
}

vector<LevelError> LevelEditor::Validate() const
{
    vector<LevelError> errs;
    LevelChecker checker(lv_.w, lv_.h);
    checker.Check(ComposeRows(), errs);
    return errs;
}
