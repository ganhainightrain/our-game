// ---------------------------------------------------------------
// debug.cpp   D1 / D 负责
// 命令行开关的解析，外加几件纯计算的小工具：
//   找空地（-tp 用）、算碰撞盒边框（-boxes 用）、fps 统计、热键。
// 这里没有 main，没有游戏循环，也没有任何窗口 API —— 全是
// "给我数据、我还你数据"的函数，所以能脱离游戏单独编译、单独测。
// ---------------------------------------------------------------

#include "debug.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>


DebugFlags gDebug;


namespace {

    bool Is(const char* a, const char* b) { return std::strcmp(a, b) == 0; }//这是比较ab是否相等
    // strcmp 相等的时候返回 0（不是返回 true），所以要写 == 0。
    // 如果直接 if (strcmp(a,b)) 那意思正好反过来 —— "不相等"，很容易看错。
    // 包一层 Is，是为了以后读代码时不用每次都在脑子里翻译一遍这个坑。

    // 严格整数：拒绝 "12abc"、""、溢出。范围外也算失败 —— 这样
    // "-tp 9999 3" 和 "-tp 12" 能报出两条不同的错。
    bool ParseInt(const char* s, int& out, int lo, int hi) {
        if (!s || !*s) return false;//如果s是空指针或者s第一个字符是结束符，就返回false
        char* end = nullptr;
        long v = std::strtol(s, &end, 10);// strtol(const char* s, char** end, int base);表示读取字符串s，碰到除了数字的字符串就停止
        //转化为10进制的long整数。读完之后把停车地址写进end。
        if (end == s || *end != '\0') return false;//end == s表示，像abc这种，*end != '\0'表示读了一半，后面还有垃圾，如12abc。
        if (v < lo || v > hi) return false;//卡范围
        out = static_cast<int>(v);
        return true;
    }
    // out 是引用（int&）：函数里写 out = ...，改的就是调用方那个变量。
    // 但只有在四道检查都过了才写 —— 失败时 out 保持原样，
    // 调用方靠"返回值是 false"就知道这次的结果不能信。
    // 为什么不用 atoi："abc" 会被它当成 0，"12abc" 会被它当成 12，
    // 而且它不告诉你有没有出错。strtol 给了我们 end 指针，才有得判。


    // 所有报错都走这里：把"模板 + 一个参数"格式化成一句话。
    // 这样每个出错分支都只需要 return Fail(...)，不用各写一遍 snprintf。
    DebugParse Fail(char* err, int cap, const char* msg, const char* arg)
        //char* err —— 往哪写
        //int cap —— 最多能写多少
        //const char* msg —— 要说的那句话的模板
        //const char* arg —— 插进占位符的那个东西
    {
        if (err && cap > 0) {
            if (arg) std::snprintf(err, static_cast<size_t>(cap), msg, arg);
            else     std::snprintf(err, static_cast<size_t>(cap), "%s", msg);
            //int snprintf(char* buf, size_t cap, const char* fmt, ...) s-n-printf==string + n + printf；
            // buf：写到哪； cap：最多写多少，包括'\0': fmt:格式串； ...：后面跟0或者要插入的值
            //最多写 cap - 1 个可见字符，绝不越界。
            //自动在末尾补 '\0'，所以结果一定是个合法的 C 字符串。
            //返回"它本来想写多长" —— 如果这个数 ≥ cap，说明被截断了（这里没检查返回值，等于接受截断；cap 是 256，七条信息都远短于此，够用）。
        }
        return DebugParse::Error;
    }
    // else 那一支为什么单独写 "%s"：因为 msg 不带占位符时，
    // 直接 snprintf(err, cap, msg) 里如果 msg 恰好含有 %，会被当成格式符。
    // 用 "%s" 把 msg 当"数据"传，就不会有这个问题。
    // 返回值固定 Error，是为了让调用方写 return Fail(...) 一行就能
    // 既填了错误信息、又返回了错误结局。

} // namespace

DebugParse DebugParseArgs(int argc, char** argv, DebugFlags& out,
    char* err, int errCap) {
    // 先攒在本地，整条命令解析成功才交给调用方。这样中途报错时
    // out 仍是全关的默认值，不会有"半截配置"带进游戏。
    out = DebugFlags{};
    DebugFlags f;
    if (err && errCap > 0) err[0] = '\0';
    // DebugFlags{} 是"值初始化"：所有成员回到各自默认值（god=false 这类）。
    // 开场先把它写一遍，保证"解析失败"时 out 一定是干净的。
    // f 是暂存区，全部解析成功才在最后 out = f 提交。
    // err[0] = '\0' 把错误缓冲先清成空串，调用方看空串就知道没出错。

    for (int i = 1; i < argc; ++i) {
        // i 从 1 开始：argv[0] 是 exe 自己的路径，不算参数。
        const char* a = argv[i];
        if (!a || !*a) continue;
        // 空参数（多打了个空格之类）直接跳过，
        // 不让它掉到最后的"unknown argument"里报一句莫名其妙的错。

        if (Is(a, "-h") || Is(a, "--help") || Is(a, "-help") || Is(a, "/?"))
            return DebugParse::Help;
        // 四种写法都认：-h / --help / -help 是老习惯，/? 是 Windows 老风格。

        if (Is(a, "-god")) { f.god = true; continue; }
        if (Is(a, "-boxes")) { f.boxes = true; continue; }
        if (Is(a, "-fps")) { f.fps = true; continue; }
        // 开关型参数不占后面的 token，所以只 continue，不 ++i。

        if (Is(a, "-give")) {
            int n = 1;
            // 只有下一个 token 是数字才吃掉它，否则 "-give -god" 里的 -god 仍然生效
            if (i + 1 < argc && argv[i + 1] && argv[i + 1][0] != '-') {
                if (!ParseInt(argv[i + 1], n, 1, 999))
                    return Fail(err, errCap, "-give needs a count 1..999, got '%s'", argv[i + 1]);
                ++i;
            }
            f.giveN = n;
            continue;
        }
        // -give 是"可选参数"：-give 单独用 = 给 1 把，-give 5 = 给 5 把。
        // 判据是 argv[i+1][0] != '-'：下一个东西要是也以 - 开头，
        // 那它多半是别的开关（-god），不能当数字吃掉。这一步就是"先偷看再决定"。
        // 副作用要知道：-give -1 会因为 -1 以 - 开头而走到最后报
        // unknown argument（看着有点怪），但 -tp -1 5 会老实报范围错，
        // 因为 -tp 的两个参数是必选的，必须读。

        if (Is(a, "-tp")) {
            int x = 0, y = 0;
            if (i + 2 >= argc)
                return Fail(err, errCap, "-tp needs two tile coords: -tp X Y", nullptr);
            // -tp 后面必须还有两个 token，也就是 i+1 和 i+2 都要存在。
            // 例：只敲了 "game.exe -tp 3"，argc 是 3，i 是 1，i+2 是 3，
            // 3 >= 3 成立 → 报缺参。
            // 这条 Fail 传 nullptr 是因为这句文案里没有 '%s' 要填。
            if (!ParseInt(argv[i + 1], x, 0, 4095))
                return Fail(err, errCap, "-tp X must be a tile number 0..4095, got '%s'", argv[i + 1]);
            if (!ParseInt(argv[i + 2], y, 0, 4095))
                return Fail(err, errCap, "-tp Y must be a tile number 0..4095, got '%s'", argv[i + 2]);
            f.tpX = x;
            f.tpY = y;
            i += 2;
            continue;
        }
        // 这里故意给了四条互不相同的错误文案，是为了让用户一眼看出
        // 到底是"少写了坐标"还是"X 不是数字"还是"Y 不是数字"。
        // i += 2 是把 X、Y 两个 token 一次消费掉，循环下次直接看后面的参数。
        // 上限 4095：地图再大也大不过 4096 格，顺便挡住手滑写的一长串数字。

        if (Is(a, "--frames")) {
            int n = 0;
            if (i + 1 >= argc)
                return Fail(err, errCap, "--frames N: missing count", nullptr);
            if (!ParseInt(argv[i + 1], n, 1, 1000000))
                return Fail(err, errCap, "--frames N: bad count '%s'", argv[i + 1]);
            f.runFrames = n;
            ++i;
            continue;
        }
        // --frames 只收一个数，吃掉了就 ++i。
        // 下限 1（跑 0 帧没意义），上限 1000000 防止写个天文数字卡死。

        return Fail(err, errCap, "unknown argument '%s' (try -h)", a);
        // 整个循环是"平坦 if + continue"的写法：每个分支自己处理完就走，
        // 谁都不认领就掉到最后这一行报错。
        // 好处是以后加新开关只要在上面插一段，不用改下面的结构。
    }
    out = f;
    return DebugParse::Ok;
    // 全部解析完才提交。前面任何一条 return Fail 都跳过了这两行，
    // 所以 out 会保持开场那个"全关"的状态。
}

void DebugPrintUsage(const char* exeName) {
    // 全部用 printf 打 ASCII，不用 std::cout，也不打中文：
    // 控制台代码页 936 下中文会乱码；
    // 另外自动测试要抓这串输出，纯 ASCII 最好比对。
    std::printf("Usage: %s [options]\n", exeName ? exeName : "game.exe");
    // exeName 有可能传 nullptr，用 ?: 兜一个默认值。
    // 直接让 %s 收到空指针是未定义行为（常见是打印出 "(null)" 或者崩）。
    std::printf("  -god            no damage (survival testing)\n");
    std::printf("  -boxes          draw collision boxes\n");
    std::printf("  -fps            show frame rate\n");
    std::printf("  -give [N]       give N keys (default 1)\n");
    std::printf("  -tp X Y         teleport to tile X,Y (snaps to nearby free tile)\n");
    // 括号里那句 "snaps to nearby free tile" 是实话：传送到墙里的时候，
    // DebugFindFreeTile 会在附近找一格空地把他放下来，而不是卡在墙里。
    std::printf("  --frames N      run N frames then quit (automated check)\n");
    std::printf("  -h, --help      show this help\n");
    std::printf("\nKeys: F1 fps   F2 boxes   F3 god\n");
    // 单独一段列运行时热键，因为很多人不看命令行，直接进游戏按 F1。
    std::printf("Example: %s --frames 600 -fps -boxes > shot.txt\n", exeName ? exeName : "game.exe");
    // 给一条能直接抄的例子：跑 600 帧、显示帧率和盒子，输出重定向到文件。
    // 这是自动测试最常用的那条命令。
}

void DebugPrintState(const DebugFlags& f) {
    char tp[24];
    if (f.tpX >= 0) std::snprintf(tp, sizeof(tp), "(%d,%d)", f.tpX, f.tpY);
    else            std::snprintf(tp, sizeof(tp), "-");
    // 先把传送目标格式化成一小段字符串，再用一个 %s 打出去。
    // 这样"没指定"就能打成 "-"，不用把整行格式在 if / else 里各写一遍。
    // 24 字节够用："(4095,4095)" 最多 11 个字符，加结尾 '\0' 还有富余。
    std::printf("[DEBUG] god=%s  boxes=%s  fps=%s  give=%d  tp=%s  frames=%d\n",
        f.god ? "on" : "off", f.boxes ? "on" : "off", f.fps ? "on" : "off",
        f.giveN, tp, f.runFrames);
    // 为什么用 "[DEBUG] key=value" 这种格式：
    //   1. 用户可以把这一行原样贴进 bug 单，别人一看就知道他当时的开关；
    //   2. 脚本能 grep：game.exe --frames 600 | findstr "\[DEBUG\]"
}

bool DebugFindFreeTile(DebugBlockedFn blocked, void* user,
    int mapW, int mapH,
    int wantX, int wantY,
    int& outX, int& outY) {
    if (!blocked || mapW <= 0 || mapH <= 0) return false;
    // 没给我判断挡人的办法，或者地图尺寸是 0 / 负数，就没法算，
    // 直接说"找不到"，让调用方保持原位。

    if (wantX < 0) wantX = 0;
    if (wantY < 0) wantY = 0;
    if (wantX > mapW - 1) wantX = mapW - 1;
    if (wantY > mapH - 1) wantY = mapH - 1;
    // 先把请求的坐标夹到地图范围内（钳位）。
    // 这样 "-tp 9999 9999" 不会直接失败，而是从地图右下角开始找，
    // 更符合"我想去那边"的意图。四条 if 比 std::clamp 更老派但更直白。

    auto freeAt = [&](int x, int y) -> bool {
        if (x < 0 || y < 0 || x >= mapW || y >= mapH) return false;
        return !blocked(x, y, user);
        };
    // 这是 C++ 的 lambda，等于在函数里临时写了一个小函数 freeAt。
    // [&] 表示它可以用外面的 blocked / user / mapW / mapH。
    // 越界的格子当成"不能站"（false），所以后面不用每处都判边界。
    // 注意 blocked 返回的是"挡住人吗"，所以这里要取反：不挡 = 能站。

    if (freeAt(wantX, wantY)) { outX = wantX; outY = wantY; return true; }
    // 最常见的情况：目标本来就空着，直接用，一步都不用多走。

    const int kMaxRing = 8;
    for (int r = 1; r <= kMaxRing; ++r) {
        // 从半径 1 开始一圈一圈往外扩，最多扩到 8 格。
        // 为什么是螺旋而不是从头扫一遍地图：
        // 扫全图会把人扔到地图另一头，玩家的意思明明是"就在这儿附近"。
        // 螺旋保证"离目标最近的那格空地"先被找到。
        for (int dy = -r; dy <= r; ++dy) {
            for (int dx = -r; dx <= r; ++dx) {
                // 只走这一圈的边缘
                if (dx != -r && dx != r && dy != -r && dy != r) continue;
                // 上面这个是关键：半径 r 的方框里，内圈格子上一轮已经查过了，
                // 这里只要"四条边"，否则同一个格子会被查很多遍。
                if (freeAt(wantX + dx, wantY + dy)) {
                    outX = wantX + dx;
                    outY = wantY + dy;
                    return true;
                }
            }
        }
    }
    return false;
    // 8 圈之内全是墙就放弃。为什么不无限往外扩：
    // 说明这块区域整个是实心的，再往外找出来的位置已经没有意义了，
    // 而且无限扩展在"整张图都是墙"时会跑很久。
    //
    // 已知局限（以后可以改）：这里只判断"这一格本身挡不挡人"，
    // 没判断"一个 1.8 格高的人站进来会不会顶到头"。
    // 所以天花板很矮的格子可能被当成空地，人传送过去会卡住。
    // 要修就把回调改成"这一格能不能站下一个完整的人"，或者传进来身高。
}

int DebugRectOutline(const DebugRect& r, int camX, int viewW, int viewH,
    DebugCell* cells, int cap) {
    if (!cells || cap <= 0 || viewW <= 0 || viewH <= 0) return 0;
    // 参数不合法就返回 0 格 —— 调用方按"写了 0 个"去循环，什么都不会画，
    // 也不会写到空指针上。

    const int left = static_cast<int>(std::floor(r.x - static_cast<float>(camX)));
    // 世界坐标减去相机左边缘，就变成"屏幕左数第几格"，再向下取整。
    const int right = static_cast<int>(std::ceil(r.x - static_cast<float>(camX) + r.w)) - 1;
    // 右边缘是 x + w，向上取整，最后再 -1。
    // 为什么 -1：一个宽 0.8、放在 2.5 的盒子，占了 2.5 ~ 3.3，
    // 其实只压住第 2 格，不该算到第 3 格。
    // 要是漏了这个 -1，0.8 宽的盒子会被画成 2 格宽。
    const int top = static_cast<int>(std::floor(r.y));
    const int bottom = static_cast<int>(std::ceil(r.y + r.h)) - 1;
    // 纵向没有减 camY：本作地图高就是 18 行，正好等于窗口高，
    // 相机只横向动，所以不需要纵向偏移。
    // 以后要做上下滚动的房间，这里就得改成 r.y - camY，
    // 同时函数签名要加一个 camY 参数（所有调用点都要跟着改）。

    int n = 0;
    auto put = [&](int sx, int sy, char ch) {
        if (n >= cap) return;
        if (sx < 0 || sy < 0 || sx >= viewW || sy >= viewH) return;
        cells[n].sx = sx;
        cells[n].sy = sy;
        cells[n].ch = ch;
        ++n;
        };
    // 每往数组里放一格都要过两道闸：
    //   1. n >= cap  —— 数组满了就丢，绝不越界写；
    //   2. 超出可视区 —— 相机外的部分直接丢，屏幕画不到那儿。
    // 因为这里挡了越界，外面的调用方就不用再判了。

    for (int x = left; x <= right; ++x) {
        const char ch = (x == left || x == right) ? '+' : '-';
        put(x, top, ch);
        if (bottom != top) put(x, bottom, ch);
    }
    // 先画横边：最左和最右两格用 '+' 当角，中间用 '-'。
    // if (bottom != top) 是防止盒子只有 1 格高时上下边重在一起（那样会画两遍）。

    for (int y = top + 1; y <= bottom - 1; ++y) {
        put(left, y, '|');
        if (right != left) put(right, y, '|');
    }
    // 再画竖边：跳过最高和最低那两行（角已经被横边占了），用 '|'。
    // 同理，right != left 是防止 1 格宽的盒子左右边重在一起。

    return n;
    // 返回实际写了几格，调用方 for (i < n) put(cells[i]) 就行。
}

void DebugFpsFrame(FpsCounter& c) {
    if (c.t0 == std::chrono::steady_clock::time_point{})
        c.t0 = std::chrono::steady_clock::now();
    // t0 还是全零，说明这是第一帧，把起点设成"现在"。
    // steady_clock 是单调时钟，只会往前走，不会被系统时间校准往回跳；
    // 算时间间隔必须用它，用 system_clock 一旦对时就会算出负数。

    ++c.frames;
    const auto now = std::chrono::steady_clock::now();
    const double dt = std::chrono::duration<double>(now - c.t0).count();
    // 两个时间点相减得到一个 duration，再转成 double 秒。

    if (dt < 0.5 || c.frames <= 0) return;
    // 窗口没满 0.5 秒就先不报数，数字会乱跳。
    // 为什么不用"1 除以这一帧的 dt"当帧率：
    //   1. 单帧时间抖动很大（这帧 8ms、下帧 25ms），算出来肉眼没法读；
    //   2. 每帧都 printf 一次，打印本身的开销比要测的东西还大，
    //      测出来的就不是游戏的帧率了。

    c.fps = static_cast<float>(c.frames / dt);
    c.frameMs = static_cast<float>(dt * 1000.0 / c.frames);
    // 帧率 = 这一窗口画了几帧 ÷ 用了几秒；
    // 每帧毫秒 = 总毫秒 ÷ 帧数。两个一起显示，因为 1/60≈16.7ms 才好对照。
    c.frames = 0;
    c.t0 = now;
    // 结算完把窗口清零，从这一刻重新开始数。
}

void DebugFpsText(const FpsCounter& c, char* buf, int cap) {
    if (!buf || cap <= 0) return;
    // 没给缓冲区就不用管，什么也不做。
    std::snprintf(buf, static_cast<size_t>(cap), "FPS %.1f  %.1fms", c.fps, c.frameMs);
    // %.1f 是"小数点后一位"，60.04 会打成 "60.0"。
    // cap 要 static_cast 成 size_t：snprintf 的第二个参数是无符号的，
    // 传个负数进去会被解释成一个巨大的正数，然后直接写爆缓冲区。
}

bool DebugHotkey(int vk, DebugFlags& f) {
    switch (vk) {
    case 0x70: f.fps = !f.fps;   return true;   // F1
    case 0x71: f.boxes = !f.boxes; return true;   // F2
    case 0x72: f.god = !f.god;   return true;   // F3
    default:   return false;
    }
    // 0x70 / 0x71 / 0x72 就是 Windows 虚拟键码里的 F1 / F2 / F3。
    // 这里故意直接写数字，而不是写 VK_F1：那些宏在 <windows.h> 里，
    // include 它就把整个 Win32 拖进 debug 模块，违反约束 1。
    // 这几个键码是 Windows 早期定死、永远不会变的，写数字很安全。
    // ！f.x 是取反 —— 按一下开、再按一下关，不用另外记状态。
    // 每个 case 返回 true = "这个键我处理了"；
    // default 返回 false = "不归我管，你继续往下传"。
}
