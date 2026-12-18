# 《终端骑士》C 组 · 李松原 · 控制台输入、画面与结算

按「读键 → 转成玩家输入 → 逻辑更新 → 世界坐标投影 → 写画布 → 屏幕显示」顺序阅读。每个代码块对应可在真实画面看到的结果。

本篇有 **6 个连续源码段，共 458 行**。摘录包含原文件中的空行和注释，引用位置按当前工作区标注。验收时按登记表说明实际贡献。

[返回四人验收手册](终端骑士_四人代码验收手册.md)

## 源码目录

| 顺序 | 连续源码 | 行数 |
| --- | --- | ---: |
| 1 | 字符、颜色数组和一整帧输出 | 77 |
| 2 | 从控制台取键到形成按下、按住两种状态 | 65 |
| 3 | 坐标换算、裁剪和场景地形绘制 | 86 |
| 4 | 角色状态、技能栏与运行提示 | 115 |
| 5 | 章节剧情卡与通关结算怎么从数据变成屏幕 | 62 |
| 6 | 主循环中的输入与暂停分支 | 53 |

## 1 字符、颜色数组和一整帧输出

源码位于第 103 至 179 行。 [micro_light.cpp](../our%20game/src/micro_light.cpp#L103)

### 按执行顺序读

1. `fb[y][x]` 保存屏幕格的字符，`fc[y][x]` 保存颜色。`clearFB` 逐行逐列把旧帧清到空格，再给底栏使用另一种背景。
2. `glyphWidth` 计算字符占几列。写两列宽的字时，下一列留作占位。`clearGlyphAt` 会先清掉可能被部分覆盖的旧宽字符。
3. `put` 在写入前检查列和行，`drawText` 将一行字符串交给 `put`，按字符实际宽度推进列号。
4. `flushFB` 把一帧拼成字符串，用 ANSI 序列移到画面起点。只有颜色变了才写新颜色序列，宽字占位格会跳过。优先写控制台，重定向时用 UTF-8 写字节。

### 用例子检查结果

拿 23 行窗口举例，底栏从第 18 行起。用断点看 `fb[18][0]` 在清屏到写 HUD 时变化，再看 `fc` 怎样保存颜色。

### 验收追问

两层循环负责的是屏幕尺寸，地图开得再大也只输出窗口宽高的字符。

### 连续源码

```cpp
// 源码详解（C 第 1 段）由李松原完成。AI 参与情况见文件头。
static_assert(std::size(COL) == C_COUNT);
constexpr int MIN_COLS = 80, MIN_ROWS = 23, MAX_COLS = 132, MAX_ROWS = 42, HUD_ROWS = 5;
static int columns = MIN_COLS, lines = MIN_ROWS;
static wchar_t       fb[MAX_ROWS][MAX_COLS];
static unsigned char fc[MAX_ROWS][MAX_COLS];
static int hudStart() { return lines - HUD_ROWS; }
// 成员详讲 C1：用两层循环重置字符和颜色缓冲。
static void clearFB() {
    for (int y = 0; y < lines; ++y)
        for (int x = 0; x < columns; ++x) {
            fb[y][x] = L' ';
            fc[y][x] = y >= hudStart() ? C_PANEL : C_NONE;
        }
}
static int glyphWidth(wchar_t ch) {
    return (ch >= L'\u3400' && ch <= L'\u9fff') || (ch >= L'\u3000' && ch <= L'\u303f') ||
           (ch >= L'\uff01' && ch <= L'\uff60') ? 2 : 1;
}
static void clearGlyphAt(int x, int y) {
    if (fb[y][x] == 0 && x > 0) fb[y][x - 1] = L' ';
    else if (x + 1 < columns && fb[y][x + 1] == 0) fb[y][x + 1] = L' ';
    fb[y][x] = L' ';
}
static void put(int x, int y, wchar_t ch, int color) {
    const int width = glyphWidth(ch);
    if (x < 0 || x + width > columns || y < 0 || y >= lines) return;
    clearGlyphAt(x, y);
    if (width == 2) {
        clearGlyphAt(x + 1, y);
        fb[y][x + 1] = 0;
        fc[y][x + 1] = static_cast<unsigned char>(color);
    }
    fb[y][x] = ch;
    fc[y][x] = (unsigned char)color;
}
static void drawText(int row, const wchar_t* s, Color color, int col = 0) {
    for (; *s && col < columns; ++s) {
        put(col, row, *s, color);
        col += glyphWidth(*s);
    }
}
static void flushFB(HANDLE output, bool console) {
    static std::wstring out;
    out.clear();
    out.reserve(lines * columns * 8);
    out += L"\x1b[H";
    for (int y = 0; y < lines; ++y) {
        int cur = -1;
        for (int x = 0; x < columns; ++x) {
            if (!fb[y][x]) continue;
            const int c = fc[y][x];
            if (c != cur) {
                out += L"\x1b[0;";
                out += COL[c];
                out += L'm';
                cur = c;
            }
            out += fb[y][x];
        }
        out += y + 1 < lines ? L"\x1b[0m\r\n" : L"\x1b[0m";
    }
    if (console) {
        DWORD written = 0;
        if (WriteConsoleW(output, out.data(), static_cast<DWORD>(out.size()), &written, nullptr))
            return;
    }
    // Redirected frame captures use UTF-8 regardless of the console code page.
    static std::string utf8;
    const int length = WideCharToMultiByte(CP_UTF8, 0, out.data(), static_cast<int>(out.size()),
                                           nullptr, 0, nullptr, nullptr);
    utf8.resize(length);
    WideCharToMultiByte(CP_UTF8, 0, out.data(), static_cast<int>(out.size()),
                        utf8.data(), length, nullptr, nullptr);
    DWORD written = 0;
    WriteFile(output, utf8.data(), static_cast<DWORD>(utf8.size()), &written, nullptr);
}
```


## 2 从控制台取键到形成按下、按住两种状态

源码位于第 328 至 392 行。 [micro_light.cpp](../our%20game/src/micro_light.cpp#L328)

### 按执行顺序读

1. 构造时打开控制台输入句柄，必要时回退到专门的控制台输入设备，设置控制台模式。析构时归还本对象负责的资源。
2. `Poll` 开头清空「本轮刚按下」的数组，再批量读取当前等待的按键和焦点事件。失去焦点时清空按住状态。
3. 松键解除屏蔽。按下事件用更新前的 `held` 判断是不是刚按，若没有被屏蔽才写入 `pressed`，最后才更新 `held`。
4. `SuppressHeld` 用在关闭剧情时。还按住的键先被屏蔽，松开后重新按才会被当成新的游戏输入。

### 用例子检查结果

按住 D，`Held('D')` 在后续轮继续为真。用空格关剧情并一直按住，移动和跳跃不会从这个动作触发。

### 验收追问

用户说「按键卡住」时，先看有没有收到松键或失焦事件，再看主循环把哪个数组转给了角色。

### 连续源码

```cpp
// 源码详解（C 第 2 段）由李松原完成。实现代码由 AI 生成或改写。
class ConsoleKeyboard {
public:
    explicit ConsoleKeyboard(bool enabled) {
        if (!enabled) return;
        input = GetStdHandle(STD_INPUT_HANDLE);
        if (!GetConsoleMode(input, &oldMode)) {
            // A debugger or a launcher may redirect stdin while a console is still attached.
            input = CreateFileW(L"CONIN$", GENERIC_READ | GENERIC_WRITE,
                                FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                OPEN_EXISTING, 0, nullptr);
            if (input == INVALID_HANDLE_VALUE) return;
            ownsHandle = true;
            if (!GetConsoleMode(input, &oldMode)) return;
        }
        available = true;
        // Quick Edit can pause a classic console while its text is being selected.
        changedMode = SetConsoleMode(input, (oldMode | ENABLE_EXTENDED_FLAGS | ENABLE_WINDOW_INPUT) &
            ~(ENABLE_QUICK_EDIT_MODE | ENABLE_VIRTUAL_TERMINAL_INPUT)) != 0;
    }
    ~ConsoleKeyboard() {
        if (changedMode) SetConsoleMode(input, oldMode);
        if (ownsHandle) CloseHandle(input);
    }
    ConsoleKeyboard(const ConsoleKeyboard&) = delete;
    ConsoleKeyboard& operator=(const ConsoleKeyboard&) = delete;

    bool Available() const { return available; }
    bool Held(int key) const { return held[key] && !suppressed[key]; }
    bool Pressed(int key) const { return pressed[key]; }
    bool AnyPressed() const { return std::ranges::any_of(pressed,[](bool down) { return down; }); }
    void SuppressHeld() { suppressed = held; pressed.fill(false); }

    // 成员详讲 C3：区分本轮刚按下和持续按住，松键时解除抑制。
    void Poll() {
        pressed.fill(false);
        if (!available) return;
        DWORD waiting = 0;
        if (!GetNumberOfConsoleInputEvents(input, &waiting) || waiting == 0) return;
        INPUT_RECORD events[64];
        DWORD received = 0;
        const DWORD capacity = static_cast<DWORD>(std::size(events));
        if (!ReadConsoleInputW(input, events, std::min(waiting, capacity), &received)) return;
        for (DWORD i = 0; i < received; ++i) {
            const auto& event = events[i];
            if (event.EventType == FOCUS_EVENT && !event.Event.FocusEvent.bSetFocus) {
                held.fill(false);
                pressed.fill(false);
                suppressed.fill(false);
            }
            if (event.EventType != KEY_EVENT) continue;
            const auto& key = event.Event.KeyEvent;
            const auto code = key.wVirtualKeyCode;
            if (code == 0 || code >= held.size()) continue;
            if (!key.bKeyDown) suppressed[code] = false;
            if (key.bKeyDown && !held[code] && !suppressed[code]) pressed[code] = true;
            held[code] = key.bKeyDown != FALSE;
        }
    }
private:
    HANDLE input = INVALID_HANDLE_VALUE;
    DWORD oldMode = 0;
    bool available = false, ownsHandle = false, changedMode = false;
    std::array<bool, 256> held{}, pressed{}, suppressed{};
};
```


## 3 坐标换算、裁剪和场景地形绘制

源码位于第 395 至 480 行。 [micro_light.cpp](../our%20game/src/micro_light.cpp#L395)

### 按执行顺序读

1. `Viewport` 中的 X、Y 将世界位置乘显示比例，取整并减镜头偏移。Y 加一是因为屏幕首行给了标题。
2. `Cell` 限制地形字符只能写入正文画面，列裁剪由 `put` 处理。`Point` 允许调用方直接传世界坐标。
3. `DrawTerrain` 根据镜头边界求出需要查看的最后一行和最后一列，再从屏幕左上对应的地图格开始绘制。
4. 主逻辑按同一个地图字符区分墙、平台、危险区域与背景。显示比例决定一格地形画成几列和几行，配色按地区切换；地形碰撞规则由物理模块处理。

### 用例子检查结果

若 `tileWidth=3,left=24,x=10.5`，输出列为 7。若镜头左偏移增至 27，同一点显示在第 4 列。按 Z 可以看到比例改变。

### 验收追问

画面里的字符格比逻辑地图格细，判断移速与碰撞时仍然用世界格。

### 连续源码

```cpp
// 源码详解（C 第 3 段）由李松原完成。实现代码由 AI 生成或改写。
// 成员详讲 C4：把世界坐标按单格尺寸缩放，再扣掉镜头偏移。
struct Viewport {
    int tileWidth, tileHeight, left, top;
    int X(float x) const { return static_cast<int>(std::floor(x * tileWidth)) - left; }
    int Y(float y) const { return 1 + static_cast<int>(std::floor(y * tileHeight)) - top; }
    void Cell(int x, int y, wchar_t glyph, Color color) const {
        if (y > 0 && y < hudStart()) put(x, y, glyph, color);
    }
    void Point(float x, float y, wchar_t glyph, Color color) const {
        Cell(X(x), Y(y), glyph, color);
    }
};

void DrawTerrain(const Viewport& view, const TileMapView& map, int region, int frame) {
    static constexpr Color depth[] = {C_DEPTH,C_PUMP,C_DOME,C_DUCT,C_FORGE,C_ARCHIVE,C_CORE,
                                      C_DUCT,C_DOME,C_ARCHIVE,C_FORGE};
    static constexpr Color ledge[] = {C_PLAT,C_PUMP_PLAT,C_DOME_PLAT,C_DUCT_PLAT,C_FORGE_PLAT,
                                      C_ARCHIVE_PLAT,C_CORE_PLAT,C_DUCT_PLAT,C_DOME_PLAT,
                                      C_ARCHIVE_PLAT,C_FORGE_PLAT};
    static_assert(std::size(depth) == Campaign::Rooms && std::size(ledge) == Campaign::Rooms);
    const int sx = view.tileWidth, sy = view.tileHeight;
    const int right = std::min(map.w, (view.left + columns + sx - 1) / sx);
    const int bottom = std::min(map.h, (view.top + hudStart() - 1 + sy - 1) / sy);
    for (int y = view.top / sy; y < bottom; ++y) {
        for (int x = view.left / sx; x < right; ++x) {
            const int zone = region < 0 ? 0 : Campaign::RegionAt(static_cast<float>(x),static_cast<float>(y));
            const int palette = zone >= 0 ? zone : region;
            const char tile = map.at(x,y);
            const int col = x * sx - view.left;
            const int row = 1 + y * sy - view.top;
            if (tile == '~' || tile == 'G' || tile == 'X' || tile == '^') {
                const Color color = tile == '~' || tile == '^' ? C_WARN : tile == 'G' ? C_BOLT : C_PULSE;
                for (int i = 0; i < sy; ++i)
                    for (int j = 0; j < sx; ++j) {
                        const wchar_t glyph = tile == '^' ? (i == sy - 1 && j % 2 == 0 ? L'^' : L' ') :
                            tile == '~' ? ((i+j+frame/3)%3 ? L'>' : L'-') :
                            tile == 'G' ? (i ? L'|' : L'=') : ((i+j+y)%3 ? L'#' : L'\\');
                        if (glyph != L' ') view.Cell(col+j,row+i,glyph,color);
                    }
            } else if (tile == '#') {
                const bool top = map.at(x,y-1) != '#';
                const bool start = x % 5 == 0 || map.at(x-1,y) != '#';
                for (int i = 0; i < sy; ++i)
                    for (int j = 0; j < sx; ++j) {
                        const bool lip = top && i == 0;
                        const wchar_t glyph = lip ? (start && j == 0 ? L'+' : L'=') :
                            start && j == 0 ? L'|' : (x % 7 == 3 && j == sx / 2 ? L':' : L' ');
                        view.Cell(col + j, row + i, glyph, lip ? C_EDGE : C_STEEL);
                    }
            } else if (tile == '=') {
                for (int j = 0; j < sx; ++j) {
                    const bool start = j == 0 && map.at(x-1,y) != '=';
                    const bool end = j == sx - 1 && map.at(x+1,y) != '=';
                    view.Cell(col + j, row, start ? L'[' : end ? L']' : L'-', ledge[palette]);
                    if (sy > 1) view.Cell(col + j, row + 1, start || end ? L'|' : L' ', C_STEEL);
                }
            } else if (tile == 'E') {
                for (int i = 0; i < sy; ++i)
                    for (int j = 0; j < sx; ++j)
                        view.Cell(col + j, row + i, j == 0 ? L'[' : j == sx - 1 ? L']' : L' ', C_EXIT);
                view.Cell(col, row - 1, L'\\', C_EXIT);
                view.Cell(col + sx - 1, row - 1, L'/', C_EXIT);
            } else {
                const int bay = x / 7, panel = x % 7;
                const bool tower = y >= 5 + (bay * 11 % 8) && panel < 6;
                if (tower) {
                    const bool window = (panel == 2 || panel == 4) && (y + bay) % 4 == 0;
                    for (int i = 0; i < sy; ++i)
                        for (int j = 0; j < sx; ++j)
                            view.Cell(col + j, row + i,
                                      panel == 0 && j == 0 ? L'|' :
                                      palette == 5 && i == 0 && y % 3 == 0 ? L'-' : L' ',
                                      panel == 0 && j == 0 ? C_RIB : depth[palette]);
                    if (window) {
                        const wchar_t glyph = palette == 1 ? L'~' : palette == 2 ? L':' :
                            palette == 3 ? ((frame/10+bay)%2 ? L'/' : L'\\') :
                            palette == 4 || palette == 6 ? (frame/12%2 ? L'+' : L'.') : L'.';
                        view.Cell(col + sx / 2,row,glyph,palette ? depth[palette] : C_WINDOW);
                    }
                } else if ((x * 17 + y * 31) % 43 == 0)
                    view.Cell(col + sx / 2, row, L'.', C_BACK);
            }
        }
    }
}
```


## 4 角色状态、技能栏与运行提示

源码位于第 674 至 788 行。 [micro_light.cpp](../our%20game/src/micro_light.cpp#L674)

### 按执行顺序读

1. `RunnerStatus` 用 `switch` 将角色状态转成中文，`FormatTime` 将时间转成分秒，结算可以额外带小数。
2. `DrawHud` 先绘制血量、宝石、敌人数量、计时和角色状态。血格的颜色取决于血量和剩余生命。
3. 技能栏先用要求数组统计已解锁能力数量，再给各栏分配宽度。尚未解锁时那一栏会被跳过，已解锁栏在下一行显示冷却或空中跳状态。
4. 提示区按照胜利、死亡、战斗预警、临时提示与目标等条件挑选内容。F1 和 F3 的状态文字也在这里绘制。

### 用例子检查结果

在泵房 E 拾取前后，看技能栏中空格对应的文字是否新增。断点观察解锁标志，再看绘制循环如何安排位置。

### 验收追问

画面只负责根据能力标志决定显示，真正把 `AirJump` 写入世界对象的是拾取流程。

### 连续源码

```cpp
// 源码详解（C 第 4 段）由李松原完成。实现代码由 AI 生成或改写。
// 成员详讲 C2：把玩家状态枚举转换成底栏显示的中文。
const wchar_t* RunnerStatus(PState state) {
    switch (state) {
    case PState::Idle: return L"待机";
    case PState::Run: return L"奔跑";
    case PState::Jump: return L"起跳";
    case PState::Fall: return L"下落";
    case PState::Dash: return L"冲刺";
    case PState::Attack: return L"斩击";
    case PState::Hurt: return L"受击";
    case PState::Dead: return L"倒下";
    }
    return L"";
}

std::wstring FormatTime(std::chrono::steady_clock::duration time, bool fraction = false) {
    const long long milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(time).count();
    const long long minutes = milliseconds / 60000, seconds = milliseconds / 1000 % 60;
    wchar_t text[32];
    if (fraction)
        std::swprintf(text,std::size(text),L"%02lld:%02lld.%02lld",minutes,seconds,milliseconds/10%100);
    else
        std::swprintf(text,std::size(text),L"%02lld:%02lld",minutes,seconds);
    return text;
}

void DrawHud(const Player& player, const PlayerSkills& skills, int remaining, bool won,
             const FpsCounter& fps, bool overview, const Campaign::World* world,
             const Warden* boss, const wchar_t* notice) {
    wchar_t text[80];
    const int hud = hudStart();
    drawText(hud, L"生命", C_HUD, 2);
    const int healthSlots = std::min(player.maxHp, 7);
    const int filledHealth = player.Alive() ? std::max(1,player.hp*healthSlots/player.maxHp) : 0;
    for (int i = 0; i < healthSlots; ++i) {
        const Color color = i < filledHealth ? (player.hp == 1 ? C_WARN : C_HEALTH) : C_METER;
        put(8 + i * 2, hud, L'=', color);
        put(9 + i * 2, hud, L'=', color);
    }
    std::swprintf(text, std::size(text), L"%d/%d", player.hp, player.maxHp);
    drawText(hud, text, C_HUD, 23);
    if (world) std::swprintf(text, std::size(text), L"微光碎片 %02d", player.gems);
    else std::swprintf(text, std::size(text), L"微光碎片 %02d/%02d", player.gems, gGemCount);
    drawText(hud, text, C_GEM, columns / 2 - 11);
    std::swprintf(text, std::size(text), L"敌人 %02d/%02d", remaining, gEnemyCount);
    drawText(hud, text, C_HUD, columns / 2 + 9);
    if (world) drawText(hud,FormatTime(world->playedTime).c_str(),C_HUD,columns-18);
    drawText(hud, RunnerStatus(player.state), C_PLAYER, columns - 8);

    struct SkillLabel { const wchar_t* key; const wchar_t* name; Color color; };
    static constexpr SkillLabel labels[] = {
        {L"J", L"双段斩", C_SLASH},
        {L"空格", L"二段跳", C_PLAYER},
        {L"K", L"闪身冲刺", C_PLAYER},
        {L"L", L"微光弹", C_BOLT},
        {L"F", L"震荡脉冲", C_PULSE}
    };
    static constexpr Ability requirements[] = {
        Ability{},Ability::AirJump,Ability::Dash,Ability::Bolt,Ability::Pulse
    };
    int n = 0, skillX[5]{};
    for (const auto a : requirements)
        if (a == Ability{} || Has(player.abilities,a)) ++n;
    for (int i = 0, shown = 0; i < 5; ++i) {
        if (requirements[i] != Ability{} && !Has(player.abilities,requirements[i])) continue;
        const auto& skill = labels[i];
        const int col = 1 + shown * columns / n;
        skillX[i] = col;
        if (shown++ > 0) {
            put(col - 2, hud + 1, L'|', C_PANEL);
            put(col - 2, hud + 2, L'|', C_PANEL);
        }
        drawText(hud + 1, skill.key, C_MUTED, col);
        drawText(hud + 1, skill.name, skill.color, col + (i == 1 ? 5 : 2));
    }
    if (skillX[1])
        drawText(hud + 2, player.AirJumpReady() ? L"二段可用" : L"起跳后再按",
                 player.AirJumpReady() ? C_PLAYER : C_MUTED, skillX[1]);
    drawText(hud + 2, player.Combo() == 2 && player.AttackElapsed() >= 0 ? L"第二式" : L"再按接斩",
             C_MUTED, skillX[0]);
    auto cooldown = [&](int col, float seconds, float total, Color color) {
        const int filled = std::clamp(static_cast<int>(std::round((1 - seconds / total) * 5)), 0, 5);
        for (int i = 0; i < 5; ++i)
            put(col + i, hud + 2, i < filled ? L'=' : L'.', i < filled ? color : C_METER);
        if (seconds <= 0) drawText(hud + 2, L"就绪", color, col + 6);
        else {
            std::swprintf(text, std::size(text), L"%.1f 秒", std::ceil(seconds * 10) / 10);
            drawText(hud + 2, text, C_MUTED, col + 6);
        }
    };
    if (skillX[2]) cooldown(skillX[2], player.DashCooldown(), DASH_CD, C_PLAYER);
    if (skillX[3]) cooldown(skillX[3], skills.BoltCooldown(), player.BoltInterval(), C_BOLT);
    if (skillX[4]) cooldown(skillX[4], skills.PulseCooldown(), player.PulseInterval(), C_PULSE);
    if (won) drawText(hud + 3, world ? L"灯塔已重启。雾中亮起了引路灯。" : L"区域已通过", C_EXIT, 1);
    else if (!player.Alive()) drawText(hud + 3, L"微光熄灭  /  R 从当前检查点重试", C_WARN, 1);
    else if (boss && boss->Alive() && boss->Fighting()) {
        drawText(hud + 3,boss->Tell(),boss->Vulnerable() ? C_EXIT : C_WARN,1);
        if (const int direction = boss->ChargeWarningDirection())
            drawText(hud + 3,direction > 0 ? L">>>>" : L"<<<<",C_BLAST_MARK,columns-6);
    }
    else if (notice && *notice) drawText(hud + 3, notice, C_WARN, 1);
    else if (boss && boss->Alive()) drawText(hud + 3,boss->Tell(),boss->Vulnerable() ? C_EXIT : C_WARN,1);
    else drawText(hud + 3,world ? world->Objective() : L"A/D 移动  空格跳  J 攻击  W/S+L 瞄准  Q 退出",C_HUD,1);
    drawText(hud + 4, world ? L"A/D 移动  空格跳  E 互动  Tab 区域图  R 重试  Q 退出" :
        L"F1 帧率  F2 判定框  F3 无敌  F4 调试", C_MUTED, 1);
    if (!world) drawText(hud + 4, overview ? L"Z 放大" : L"Z 远景", C_MUTED, 39);
    if (world && Has(player.abilities,Ability::Bolt) && !gDebug.god)
        drawText(hud + 4, L"W/S+L 瞄准", C_MUTED, columns - 13);
    if (gDebug.fps) {
        std::swprintf(text, std::size(text), L"帧率 %.0f", fps.fps);
        drawText(hud + 4, text, C_MUTED, columns - 24);
    }
    if (gDebug.god) drawText(hud + 4, L"无敌已开启", C_GEM, columns - 12);
}
```


## 5 章节剧情卡与通关结算怎么从数据变成屏幕

源码位于第 940 至 1001 行。 [micro_light.cpp](../our%20game/src/micro_light.cpp#L940)

### 按执行顺序读

1. `DrawStory` 依次读取章节文字，根据字符宽度拆行。它先清除内容区，再画卡片，之后把字距拉开的标题、正文和继续提示各自居中。
2. 文本居中使用终端列数与文字实际占列数的差值。中文占两列，所以用字数直接居中会偏向一侧。
3. `DrawEnding` 读取已到达区域、碎片、游玩时间、死亡次数和罚时。它把显示值排到不同的行，综合用时取自世界对象。
4. 剧情是否暂停由主循环决定。这个函数只画当前卡片，角色能否更新不在绘制代码里处理。

### 用例子检查结果

用上次实测结算演算，实际游玩 31.23 秒，死亡一次罚 10 秒，综合 41.23 秒。若老师要求从前一帧查起，先看主循环的计时条件，再到结算取数。

### 验收追问

若要把罚时改为每次 15 秒，要改 `World` 的罚时计算，再校对显示与测试。

### 连续源码

```cpp
// 源码详解（C 第 5 段）由李松原完成。实现代码由 AI 生成或改写。
void DrawStory(const Campaign::StoryPanel& story) {
    constexpr int width = 66;
    std::vector<std::wstring> linesOfText;
    for (const wchar_t* line : story.lines) {
        if (!line) break;
        std::wstring row;
        int widthUsed = 0;
        for (; *line; ++line) {
            const int size = glyphWidth(*line);
            if (widthUsed + size > width-8) {
                linesOfText.push_back(row);
                row.clear();
                widthUsed = 0;
            }
            row.push_back(*line);
            widthUsed += size;
        }
        linesOfText.push_back(row);
    }
    const int left = (columns-width)/2, height = static_cast<int>(linesOfText.size())+7;
    const int top = (lines-height)/2;
    for (int y=1;y<lines;++y)
        for (int x=0;x<columns;++x) put(x,y,L' ',C_NONE);
    for (int y=0;y<height;++y)
        for (int x=0;x<width;++x) put(left+x,top+y,L' ',y<3 ? C_HEADER : C_PANEL);
    auto centered = [](int row, const std::wstring& text, Color color) {
        int cells = 0;
        for (const auto ch : text) cells += glyphWidth(ch);
        drawText(row,text.c_str(),color,(columns-cells)/2);
    };
    std::wstring title;
    for (auto ch = story.title; *ch; ++ch) {
        if (!title.empty()) title += L"  ";
        title += *ch;
    }
    centered(top+1,title,C_HEADER);
    for (int i=0;i<static_cast<int>(linesOfText.size());++i)
        centered(top+4+i,linesOfText[i],C_HUD);
    centered(top+height-2,L"按任意键继续",C_GEM);
}

void DrawEnding(const Campaign::World& world) {
    constexpr int width = 62, height = 11;
    const int left = (columns-width)/2, top = (hudStart()-height)/2;
    for (int y=0;y<height;++y)
        for (int x=0;x<width;++x) put(left+x,top+y,L' ',y==0 ? C_HEADER : C_PANEL);
    drawText(top,L"灯塔重启",C_HEADER,left+3);
    drawText(top+2,L"桥东的五个人平安过桥。",C_HUD,left+3);
    int seen=0;
    for (int i=0;i<Campaign::Rooms;++i) if (world.Visited(i)) ++seen;
    wchar_t line[80];
    std::swprintf(line,std::size(line),L"探索 %d/%d 区    碎片 %d",seen,Campaign::Rooms,world.shardCount);
    drawText(top+4,line,C_GEM,left+3);
    std::swprintf(line,std::size(line),L"游玩耗时 %ls（死亡 %d 次，罚时 +%lld 秒）",
                  FormatTime(world.playedTime,true).c_str(),world.deaths,
                  static_cast<long long>(world.PenaltyTime().count()));
    drawText(top+6,line,C_HUD,left+3);
    std::swprintf(line,std::size(line),L"综合总耗时 %ls",FormatTime(world.TotalTime(),true).c_str());
    drawText(top+7,line,C_EXIT,left+3);
    drawText(top+9,L"R 开始新旅程     Q 退出",C_MUTED,left+3);
}
```


## 6 主循环中的输入与暂停分支

源码位于第 1132 至 1184 行。 [micro_light.cpp](../our%20game/src/micro_light.cpp#L1132)

### 按执行顺序读

1. 循环开头算本轮与上轮的时间差。战役有剧情、管网图打开、角色死亡或已经胜利时，跳过游玩时间累加。`last` 仍每轮更新。
2. 有剧情时清掉累计等待的逻辑时间，用任意键关闭剧情，并调用按键屏蔽。正常游戏时才更新当轮的 `pending`，累计等待的逻辑时间最多按 0.25 秒加入。
3. 连续移动读 `Held`，按下沿用 `Pressed` 并用 `|=` 保留，避免两次逻辑步之间的短按丢掉。开关管网图时清除待执行输入。
4. R 处理结算重开或检查点重试。新旅程会建立新的世界进度；重试继续使用这轮已登记的进度。接下来的固定步长循环才真正消费输入。

### 用例子检查结果

打开 Tab 地图前记下 `playedTime`，打开几秒后保持原值，而 `last` 已更新。关地图后从原值继续累计。

### 验收追问

固定步长用于逻辑，实际游玩时长用单调时钟计，这两种时间用途独立。

### 连续源码

```cpp
        // 源码详解（C 第 6 段）由李松原完成。实现代码由 AI 生成或改写。
        if (headless) accumulator += STEP;
        else {
            keyboard.Poll();
            const auto now = std::chrono::steady_clock::now();
            // 成员详讲 C5：只累计实际游玩时间，暂停期间仍更新时间基准。
            if (world && !story.title && !showAtlas && !won && player.Alive())
                world->playedTime += now-last;
            const double elapsed = std::chrono::duration<double>(now-last).count();
            renderTime += elapsed;
            last = now;
            if (story.title) {
                accumulator = 0;
                if (keyboard.AnyPressed()) {
                    story = {};
                    keyboard.SuppressHeld();
                }
            } else {
                if (keyboard.Pressed('Q') || keyboard.Pressed(VK_ESCAPE)) break;
                accumulator += std::min(0.25,elapsed);
                pending.left = keyboard.Held('A') || keyboard.Held(VK_LEFT);
                pending.right = keyboard.Held('D') || keyboard.Held(VK_RIGHT);
                pending.jumpHeld = keyboard.Held(VK_SPACE);
                pending.jumpPressed |= keyboard.Pressed(VK_SPACE);
                pending.dashPressed |= keyboard.Pressed('K') || keyboard.Pressed(VK_SHIFT);
                pending.attackPressed |= keyboard.Pressed('J');
                pending.fireHeld = keyboard.Held('L');
                pending.firePressed |= keyboard.Pressed('L');
                pending.pulsePressed |= keyboard.Pressed('F');
                pending.aimY = static_cast<int>(keyboard.Held('S') || keyboard.Held(VK_DOWN)) -
                               static_cast<int>(keyboard.Held('W') || keyboard.Held(VK_UP));
                interact |= world && keyboard.Pressed('E');
                if (world && keyboard.Pressed(VK_TAB)) {
                    showAtlas = !showAtlas; accumulator = 0; interact = false; pending = {};
                }
                if (showAtlas) accumulator = 0;
                if (keyboard.Pressed('R')) {
                    const bool newRun = won && world;
                    if (newRun) {
                        travel = Campaign::World{};
                        travel.Enter(Campaign::Hub);
                        travel.checkpoint = travel.Here().ToWorld(travel.Here().start);
                    }
                    restart(); hitstop = 0; pending = {}; interact = false; showAtlas = false;
                    if (newRun) story = Campaign::Chapter(Campaign::Hub);
                    else if (world) say(L"已回到检查点，探索进度保留。");
                }
                if (keyboard.Pressed('Z')) { overview = !overview; cameraChanged = true; }
                for (int i = 0; i < 4; ++i) {
                    if (keyboard.Pressed(VK_F1 + i)) DebugHotkey(VK_F1 + i, gDebug);
                }
            }
        }
```

