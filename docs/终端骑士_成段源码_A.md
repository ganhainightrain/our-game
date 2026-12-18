# 《终端骑士》A 组 · 郭嘉通 · 世界与 Boss

从区域里的一个坐标开始，沿着地图拼接、跨区、拾取、机关到 Boss 的顺序读。现场可用本篇第 1、2 段解释同一张地图，再用第 3、4 段跟踪 E 或 F，最后用第 5 段回答 Boss 的追问。

本篇有 **5 个连续源码段，共 467 行**。摘录包含原文件中的空行和注释，引用位置按当前工作区标注。验收时按登记表说明实际贡献。

[返回四人验收手册](终端骑士_四人代码验收手册.md)

## 源码目录

| 顺序 | 连续源码 | 行数 |
| --- | --- | ---: |
| 1 | 房间数据如何定义整个探索路线 | 132 |
| 2 | 从局部房间拼到全局地图 | 56 |
| 3 | 靠近物品前后，世界保存了什么 | 75 |
| 4 | 光弹和脉冲如何让一列墙打开 | 47 |
| 5 | 守灯核心从预警到散热的完整实现 | 157 |

## 1 房间数据如何定义整个探索路线

源码位于第 44 至 175 行。 [campaign.cpp](../our%20game/src/campaign.cpp#L44)

### 按执行顺序读

1. `Atlas` 只在第一次调用时构造这组静态房间。每个房间都有全局原点、宽度、名称、日志、初始落点和可选维修站。
2. 先看泵房。 `RoomBase` 创建基础矩形，`Shelf` 造实心台阶，`Ledge` 放单向平台，`Fill` 加入危险地面。它们先写房间本地格子，暂时和别的房间分开。
3. `pump.pickups`、`pump.enemies`、`pump.shards` 分别存技能、出生点和碎片。这些实体的数据与地形文件分开，载入时才换成世界坐标。
4. 对比穹顶和铸炉。机关数据同时记录机关位置、触发类型、阻挡字符和阻挡列，后面的战斗模块才能告诉地图应该改哪里。
5. 看支线道具。风机工坊出强化线圈和透镜，熔渣仓出两个脉冲强化。把能力放在主线路径、强化放在支线路径后，拾取规则还会检查前置技能。

### 用例子检查结果

在泵房找到本地 `(39,15)` 的升跃线圈。把原点 `(154,22)` 加进去就是世界 `(193,37)`。若把线圈位置向右移一格，应改本地 x 为 40，并核对新格子可触达。

### 验收追问

老师问「加第十二个区域改哪里」时，从区域编号和数量、地图尺寸、`Atlas` 数据、连接地形、剧情与配色逐项检查，再加一条可达性验证。

### 连续源码

```cpp
// 源码详解（A 第 1 段）由郭嘉通完成。实现代码由 AI 生成。
const std::array<Room, Rooms>& Atlas() {
    static const auto rooms = [] {
        std::array<Room, Rooms> r;
        auto& hub = r[Hub];
        hub = RoomBase({76,22},74,L"旧城配电站",
            L"交班本最后一页：林岚，桥东值守。灯暗时请敲三下栏杆，让迟到的人听见。",
            {9,15},Cell{12,15},{17,15});
        Ledge(hub,13,20,28); Ledge(hub,11,32,43);
        Ledge(hub,12,50,60); Ledge(hub,14,62,67);
        hub.pickups = {{{56,11},Ability{}}};
        hub.enemies = {{'g',{31,15}},{'f',{58,9}},{'b',{65,15}}};
        hub.shards = {{23,12},{39,10},{63,13}};

        auto& pump = r[Pump];
        pump = RoomBase({154,22},70,L"沉降泵房",
            L"工具签收单：升跃线圈留在泵旁，备用斩刃配重放在上方的蓄水支井。",
            {5,15},Cell{8,15},{13,15});
        Shelf(pump,14,17,19); Ledge(pump,13,20,25);
        Fill(pump.rows,24,15,27,15,'^');
        Ledge(pump,14,29,34); Ledge(pump,12,45,63);
        pump.pickups = {{{39,15},Ability::AirJump}};
        pump.enemies = {{'g',{21,12}},{'g',{32,13}},{'f',{57,8}},{'g',{67,15}}};
        pump.shards = {{21,12},{31,13},{53,11},{67,15}};

        auto& dome = r[Dome];
        dome = RoomBase({199,0},68,L"断线穹顶",
            L"广播残片：桥东求助连续回传四次。雾灯滤波器将最后几次标为噪声。",
            {22,15},Cell{23,15},{25,15});
        Ledge(dome,14,14,19); Ledge(dome,12,29,38); Ledge(dome,10,40,45);
        Ledge(dome,14,44,48);
        Throat(dome,54,61,10,57,'G');
        dome.pickups = {{{33,11},Ability::Bolt}};
        dome.circuits = {{{51,9},Trigger::Bolt,'G',57,L"穹顶卷闸升起，通往风机的检修道恢复通行。"}};
        dome.enemies = {{'g',{23,15}},{'f',{33,6}},{'s',{44,9}},{'g',{64,15}}};
        dome.shards = {{17,13},{35,11},{42,9},{64,15}};

        auto& duct = r[Duct];
        duct = RoomBase({271,0},75,L"风压竖井",
            L"风机保养簿：过风口后，井道东侧是旧工坊，往下西壁另有继电间。",
            {5,15},Cell{8,15},{13,15});
        Shelf(duct,14,16,20); Ledge(duct,11,18,24); Ledge(duct,13,26,32);
        Throat(duct,34,45,11,39,'~',2);
        Ledge(duct,13,47,53); Fill(duct.rows,49,15,53,15,'^');
        Ledge(duct,12,65,72);
        duct.pickups = {{{28,15},Ability::Dash}};
        duct.enemies = {{'f',{24,8}},{'c',{30,15}},{'s',{51,12}},{'b',{68,11}}};
        duct.shards = {{19,10},{30,12},{51,12},{69,11}};

        auto& furnace = r[Furnace];
        furnace = RoomBase({236,44},110,L"余热铸炉",
            L"炉工交班：关主炉后，碎渣掉进了底下的熔渣仓。回水阀还可手动打开。",
            {99,15},Cell{99,15},{88,15});
        Ledge(furnace,13,77,91); Fill(furnace.rows,78,15,86,15,'^');
        Ledge(furnace,14,68,74); Shelf(furnace,14,54,57);
        Ledge(furnace,11,42,49); Ledge(furnace,13,19,24);
        Throat(furnace,25,39,11,32,'X');
        furnace.pickups = {{{63,15},Ability::Pulse}};
        furnace.circuits = {{{34,14},Trigger::Pulse,'X',32,L"炉渣松动，回水廊和配电站的排气盖打开了。"}};
        furnace.enemies = {{'c',{90,15}},{'s',{83,12}},{'g',{74,15}},{'b',{67,15}},
                           {'f',{54,8},true},{'g',{44,10},true},{'c',{46,15},true},{'f',{42,7},true},
                           {'g',{36,15},true},{'b',{25,15},true},{'s',{23,12},true},
                           {'f',{17,10},true},{'g',{8,15},true},
                           // Negative local x positions place enemies in the connected return gallery.
                           {'b',{-13,15},true},{'s',{-24,11},true},{'c',{-74,15},true}};
        furnace.shards = {{89,12},{72,13},{46,10},{22,12}};

        auto& archive = r[Archive];
        archive = RoomBase({4,22},68,L"绝缘档案库",
            L"最后一条记录：核心把雾里的求援当成噪声。井底可以手动复位。",
            {63,15},Cell{58,15},{42,15});
        Ledge(archive,12,45,52); Ledge(archive,14,39,43);
        Ledge(archive,11,55,61); Ledge(archive,14,8,13);
        Throat(archive,26,35,11,30,'X');
        archive.pickups = {{{49,11},Ability{}}};
        archive.circuits = {{{32,14},Trigger::Pulse,'X',30,
            L"坍塌的电缆井清开了。核心误以为街上无人，去井下手动复位。"}};
        archive.enemies = {{'g',{52,15},true},{'s',{49,10},true},{'b',{8,13},true}};
        archive.shards = {{42,13},{47,11},{58,10},{9,13}};

        auto& core = r[Core];
        core = RoomBase({7,44},62,L"灯塔核心室",
            L"复位规程：留意地面的橙色爆裂标记。等护甲散热后打断巡防。",
            {18,15},std::nullopt,{19,15});
        Ledge(core,12,27,33); Ledge(core,13,36,42); Ledge(core,12,47,53);
        Fill(core.rows,19,9,24,13,'#');
        core.enemies = {{'B',{44,15}}};
        core.shards = {{29,11},{39,12},{51,11}};

        auto& cistern = r[Cistern];
        cistern = RoomBase({153,0},42,L"蓄水支井",
            L"水位刻线旁写着：每隔半小时打一遍灯号。雾再重，也总有人等那一闪。",
            {39,15},std::nullopt,{22,15});
        Shelf(cistern,14,16,19); Ledge(cistern,12,10,16);
        Fill(cistern.rows,15,11,15,15,'^');
        cistern.pickups = {{{6,15}},{{13,11},{},Upgrade::Blade}};
        cistern.enemies = {{'f',{20,8}},{'g',{7,15}}};
        cistern.shards = {{9,15},{14,11}};

        auto& workshop = r[Workshop];
        workshop = RoomBase({351,0},44,L"风机工坊",
            L"检修单：长行程线圈放在工坊深处，校准好的远焦透镜留在高架上。",
            {4,15},std::nullopt,{10,15});
        Ledge(workshop,13,13,19); Ledge(workshop,11,20,25);
        Fill(workshop.rows,15,22,27,15,'^'); Shelf(workshop,14,30,34);
        workshop.pickups = {{{35,15},{},Upgrade::DashCoil},{{23,10},{},Upgrade::Lens}};
        workshop.enemies = {{'s',{15,12}},{'c',{33,13}},{'f',{37,9}}};
        workshop.shards = {{18,12},{32,13}};

        auto& relay = r[Relay];
        relay = RoomBase({273,21},47,L"备用继电间",
            L"继电间留有一枚连发晶体。高台上的应急电容还能给维修服补电。",
            {43,15},std::nullopt,{38,15});
        Ledge(relay,13,30,39); Shelf(relay,14,22,26); Ledge(relay,12,13,19);
        Fill(relay.rows,15,7,10,15,'^');
        relay.pickups = {{{5,15},{},Upgrade::Emitter},{{16,11}}};
        relay.enemies = {{'s',{34,12}},{'g',{23,13}},{'f',{13,8}}};
        relay.shards = {{35,12},{14,11}};

        auto& slag = r[Slag];
        slag = RoomBase({237,66},53,L"熔渣仓",
            L"炉工把脉冲用的快充电容放在井边，较大的共振环保存在熔渣池对面。",
            {19,15},std::nullopt,{22,15});
        Shelf(slag,14,25,28); Ledge(slag,13,29,35); Ledge(slag,11,37,44);
        Fill(slag.rows,15,31,36,15,'^'); Ledge(slag,13,4,8);
        slag.pickups = {{{6,12},{},Upgrade::Capacitor},{{40,10},{},Upgrade::Resonator}};
        slag.enemies = {{'b',{24,15},true},{'s',{33,12},true},{'f',{42,8},true},{'g',{46,15},true}};
        slag.shards = {{7,12},{44,10}};
        return r;
    }();
    return rooms;
}
```


## 2 从局部房间拼到全局地图

源码位于第 178 至 233 行。 [campaign.cpp](../our%20game/src/campaign.cpp#L178)

### 按执行顺序读

1. `Terrain` 先把全图填成实心墙。两层循环按每个区域的原点，把它的每一行覆盖到全局对应的行和列。
2. 只复制房间会保留房间边缘的墙。后面的 `Fill`、`Shaft` 将指定格子挖成通道，并在竖井里放落脚点。水平通道和垂直竖井由这些格子连接。
3. `RegionAt` 扫描各区域的矩形范围。左、上边界包含，右、下边界不包含，使宽 70 的区域刚好有 70 列。
4. 没归入区域矩形的通道位置会返回 `-1`。主循环可根据返回值决定是否更新区域，而物理始终读取全局地图。

### 用例子检查结果

泵房 x 范围为 `[154,224)`。让角色中心经过 x=223.9 和 x=224，说明后一位置已经出了泵房的矩形边界。跨区时完整 `Body` 继续更新。

### 验收追问

追问「区域切换是否就是传送」时，打开主循环的区域更新分支，指明这里用中心点查区域和更新区域编号。

### 连续源码

```cpp
// 源码详解（A 第 2 段）由郭嘉通完成。实现代码由 AI 生成。
const WorldRows& Terrain() {
    static const auto terrain = [] {
        WorldRows rows;
        for (auto& row : rows) row.assign(WorldWidth,'#');
        for (const auto& room : Atlas())
            for (int y = 0; y < Height; ++y)
                rows[room.origin.y+y].replace(room.origin.x,room.width,room.rows[y]);

        // Same-level service corridors.
        Fill(rows,71,29,76,37,'.');
        Fill(rows,149,29,154,37,'.');
        Fill(rows,266,9,271,15,'.');

        // The missing first flight at the pump requires the air jump to reach y=34.
        Shaft(rows,204,216,14,33,30);
        Fill(rows,214,14,220,14,'=');
        Shaft(rows,326,338,13,55,52);
        Fill(rows,331,56,338,56,'=');

        // Return from the furnace through the old heat exchanger to the hub grating.
        Fill(rows,119,51,236,59,'.');
        Shaft(rows,ReturnLeft,ReturnRight,35,59,57);
        Fill(rows,ReturnLeft,ReturnHatch,ReturnRight,ReturnHatch,'X');
        Fill(rows,147,57,157,57,'=');
        Fill(rows,149,59,154,59,'^');
        Fill(rows,172,56,185,56,'=');
        Fill(rows,193,58,202,59,'#');
        Fill(rows,207,56,218,56,'=');

        // A cable shaft from the archive lands on the sheltered edge of the arena.
        Shaft(rows,14,25,35,54,53);
        Fill(rows,18,57,24,57,'=');

        // Optional branches use the same shafts and galleries as the main route.
        Shaft(rows,180,190,14,33,32);
        Fill(rows,329,13,333,13,'=');
        Fill(rows,345,9,351,15,'.');
        Fill(rows,319,24,326,36,'.');
        Shaft(rows,247,258,56,79,77);
        Fill(rows,254,80,258,80,'=');
        Fill(rows,251,60,258,60,'=');
        return rows;
    }();
    return terrain;
}

// 成员详讲 A3：用半开范围从世界坐标找到区域。
int RegionAt(float x, float y) {
    for (int id = 0; id < Rooms; ++id) {
        const auto& room = Atlas()[id];
        if (x >= room.origin.x && x < room.origin.x + room.width &&
            y >= room.origin.y && y < room.origin.y + Height) return id;
    }
    return -1;
}
```


## 3 靠近物品前后，世界保存了什么

源码位于第 298 至 372 行。 [campaign.cpp](../our%20game/src/campaign.cpp#L298)

### 按执行顺序读

1. `NearFeet` 用横向中心和脚底判断能否交互，`TouchesTile` 扫描身体覆盖的格子来识别危险地面或电幕。
2. `Enter` 先取反读取旧的 `visited`，再更新当前区域和访问记录。 `Objective` 按区域与实际进度返回下一步提示。
3. 先读 `HasShard` 和 `TakeShard`。每个二进制位对应列表中的一个编号，通过掩码只看对应那一位，第一次收集才累计碎片总数。
4. `CanTakePickup` 同时检查已领记录及技能前置。两种拾取距离都先使用它，再由 `NearFeet` 检查接近程度。按 E 的横向范围更大。
5. `TakePickup` 负责最终修改。确认能领后设置已领标志，再根据类型解锁技能、增加生命上限或登记强化。放进 HUD 的是世界状态同步给角色后的结果。

### 用例子检查结果

泵房线圈下标为 0，首次靠近并按 E 时已领位由 0 变成 1，`abilities` 获得 `AirJump`。把断点打在 `TakePickup`，先看 `i`，再看写入前后的值。

### 验收追问

追问「先拿到增强道具会怎样」时，用脉冲快充和共振环的条件解释 `Has(abilities,Ability::Pulse)`。

### 连续源码

```cpp
// 源码详解（A 第 3 段）由郭嘉通完成。实现代码由 AI 生成。
bool NearFeet(const Body& b, Cell a, float reach) {
    return std::fabs(b.x + b.w / 2 - (a.x + 0.5f)) <= reach &&
           std::fabs(b.y + b.h - (a.y + 1.0f)) <= 0.85f;
}
bool TouchesTile(const TileMapView& map, const Body& b, char tile) {
    const int left = static_cast<int>(std::floor(b.x + 0.001f));
    const int right = static_cast<int>(std::floor(b.x + b.w - 0.001f));
    const int top = static_cast<int>(std::floor(b.y + 0.001f));
    const int bottom = static_cast<int>(std::floor(b.y + b.h - 0.001f));
    for (int y = top; y <= bottom; ++y)
        for (int x = left; x <= right; ++x)
            if (map.at(x,y) == tile) return true;
    return false;
}
// 成员详讲 A1：先判断首次到访，再更新当前区域和访问记录。
bool World::Enter(int id) {
    const bool first = !book[id].visited;
    region = id;
    book[id].visited = true;
    return first;
}
const wchar_t* World::Objective() const {
    switch (region) {
    case Cistern: return L"搜完蓄水支井，沿东侧竖井下到泵房。";
    case Workshop: return L"搜完风机工坊，原路向西回风压竖井。";
    case Relay: return L"搜完继电间，沿东侧通道回风压竖井。";
    case Slag: return L"搜完熔渣仓，沿左侧检修井爬回铸炉。";
    default: break;
    }
    if (bossDown) return L"到右端重启台按 E，把灯送回地面。";
    if (region == Core) return L"等守灯核心散热时进攻，随后手动复位。";
    if (IsLive(Archive,0)) return L"在档案库电缆井前存档，再下行前往灯塔核心。";
    if (IsLive(Furnace,0)) return region == Archive ?
        L"读停灯记录，震开电缆井入口的碎石。" : L"沿回水廊向左，爬回配电站后继续向西。";
    if (Has(abilities,Ability::Pulse)) return L"沿铸炉往左，在裂缝前释放脉冲。";
    if (Has(abilities,Ability::Dash)) return L"穿过风口，沿通风井下到铸炉。";
    if (IsLive(Dome,0)) return L"向右进入风道，找能穿过风口的相位驱动。";
    if (Has(abilities,Ability::Bolt)) return L"找闸门前的感应灯，站在下方按 W + L。";
    if (Has(abilities,Ability::AirJump)) return L"用二段跳攀上泵房右侧的断梯，查穹顶断电。";
    return L"向东进沉降泵房，找到升跃线圈，接近灯塔回路。";
}
bool World::HasShard(int id, int i) const { return (book[id].shards & (1u << i)) != 0; }
void World::TakeShard(int id, int i) {
    if (!HasShard(id,i)) { book[id].shards |= 1u << i; ++shardCount; }
}
// 成员详讲 A4：已领取的物品跳过，技能强化需满足前置能力。
bool World::CanTakePickup(int id, int i) const {
    if (book[id].items & (1u << i)) return false;
    const auto& item = Atlas()[id].pickups[i];
    if (item.ability != Ability{}) return true;
    switch (item.upgrade) {
    case Upgrade::Lens: case Upgrade::Emitter: return Has(abilities,Ability::Bolt);
    case Upgrade::DashCoil: return Has(abilities,Ability::Dash);
    case Upgrade::Capacitor: case Upgrade::Resonator: return Has(abilities,Ability::Pulse);
    case Upgrade::Vitality: case Upgrade::Blade: return true;
    }
    return false;
}
int World::NearbyPickup(const Body& body, bool interact) const {
    const auto& room = Here();
    const float reach = interact ? 2.25f : 1.30f;
    for (int i = 0; i < static_cast<int>(room.pickups.size()); ++i)
        if (CanTakePickup(region,i) && NearFeet(body,room.ToWorld(room.pickups[i].at),reach)) return i;
    return -1;
}
bool World::TakePickup(int i) {
    if (!CanTakePickup(region,i)) return false;
    book[region].items |= 1u << i;
    const auto& item = Here().pickups[i];
    if (item.ability != Ability{}) Grant(abilities,item.ability);
    else if (item.upgrade == Upgrade::Vitality) ++maxHp;
    else GrantUpgrade(upgrades,item.upgrade);
    return true;
}
```


## 4 光弹和脉冲如何让一列墙打开

源码位于第 373 至 419 行。 [campaign.cpp](../our%20game/src/campaign.cpp#L373)

### 按执行顺序读

1. `IsLive` 从区域进度读取机关的接通位，让地图更新和机关检测共享同一个结果。
2. `Bolt` 将机关位置换到世界坐标，以机关附近的小矩形和弹体做重叠检测。触发类型要是光弹，机关也要还没接通。
3. `Pulse` 采用脉冲中心到机关中心的距离判定，并让 `LineClear` 排除隔墙。条件满足时写入接通位、返回提示文字。
4. `ApplyCircuits` 再读取每个机关的记录。局部列号加区域原点得到全局列，只替换该机关配置的墙字符。接通铸炉时还打开回水廊口。渲染和碰撞下一轮都读更新后的地图。

### 用例子检查结果

铸炉机关定位命令为 `--room 5 --all-abilities -tp 36 14 -god`。退出开场后按 F，在 `ApplyCircuits` 观察待处理的机关，确认对应格子从 `X` 变为 `.`。

### 验收追问

若要调远程机关，只改变机关的坐标或射程时，应保留触发类型和阻挡列的关系，并复测关闭、开启两个状态。

### 连续源码

```cpp
// 源码详解（A 第 4 段）由郭嘉通完成。实现代码由 AI 生成。
bool World::IsLive(int id, int i) const { return (book[id].lit & (1u << i)) != 0; }
const wchar_t* World::Bolt(const Body& body) {
    for (int id = 0; id < Rooms; ++id) {
        const auto& room = Atlas()[id];
        for (int i = 0; i < static_cast<int>(room.circuits.size()); ++i) {
            const auto& circuit = room.circuits[i];
            const auto at = room.ToWorld(circuit.at);
            if (circuit.trigger == Trigger::Bolt && !IsLive(id,i) &&
                AabbOverlap(body.x,body.y,body.w,body.h,at.x+0.08f,at.y+0.08f,0.84f,0.84f)) {
                book[id].lit |= 1u << i;
                return circuit.label;
            }
        }
    }
    return nullptr;
}
const wchar_t* World::Pulse(const TileMapView& map, float x, float y, float radius) {
    for (int id = 0; id < Rooms; ++id) {
        const auto& room = Atlas()[id];
        for (int i = 0; i < static_cast<int>(room.circuits.size()); ++i) {
            const auto& circuit = room.circuits[i];
            const auto at = room.ToWorld(circuit.at);
            const float tx = at.x + 0.5f, ty = at.y + 0.5f;
            if (circuit.trigger == Trigger::Pulse && !IsLive(id,i) &&
                std::hypot(x - tx,y - ty) <= radius && Combat::LineClear(map,x,y,tx,ty)) {
                book[id].lit |= 1u << i;
                return circuit.label;
            }
        }
    }
    return nullptr;
}
// 成员详讲 A5：把已接通机关所对应的阻挡格改为空地。
void World::ApplyCircuits(WorldRows& rows) const {
    for (int id = 0; id < Rooms; ++id) {
        const auto& room = Atlas()[id];
        for (int i = 0; i < static_cast<int>(room.circuits.size()); ++i) {
            if (!IsLive(id,i)) continue;
            const auto& circuit = room.circuits[i];
            const int x = room.origin.x + circuit.column;
            for (int y = room.origin.y+1; y < room.origin.y+16; ++y)
                if (rows[y][x] == circuit.barrier) rows[y][x] = '.';
        }
    }
    if (IsLive(Furnace,0)) Fill(rows,ReturnLeft,ReturnHatch,ReturnRight,ReturnHatch,'.');
}
```


## 5 守灯核心从预警到散热的完整实现

源码位于第 8 至 164 行。 [warden.cpp](../our%20game/src/b_phys/warden.cpp#L8)

### 按执行顺序读

1. 构造函数设定身体尺寸、血量及基础攻防，`Reset` 从保存的初始位置和地面高度恢复对象。阶段按最大血量的三分之一、三分之二分界。
2. `Tell` 把当前招式变成底栏提示。爆裂先用 `MarkBlast` 标出区域，开始那一帧才由 `ApplyBlast` 检查玩家是否在范围内，并判断视线。
3. `OnHit` 只在可受击阶段扣血。弹丸由固定数组存放，`Spawn` 找空槽位，`UpdateShots` 按速度推进、按剩余距离或碰撞回收。
4. 在 `Update` 中先更新弹丸和计时。在散热结束且玩家接近时挑下一种招式，进入预警。预警结束才允许发地波、扇形弹幕、横冲或触发爆裂。
5. 第三阶段的横冲在第一冲完成后翻转方向，回到预警再冲一次。攻击结束进入 `EnterWindow`，下一段散热才给玩家反击。

### 用例子检查结果

血量为 44/66 时进入第二阶段，为 22/66 时进入第三阶段。在 `OnHit` 断点时对照 `Vulnerable()`，同一个伤害值在有护甲与散热时产生不同结果。

### 验收追问

先用 F5 玩到一次预警再切源码。被问「在哪里加招」时，依次指出招式枚举、挑选规则、提示、攻击分支、散热回归与测试。

### 连续源码

```cpp
// 源码详解（A 第 5 段）由郭嘉通完成。实现代码由 AI 生成。
Warden::Warden(float x, float floor) : Enemy(x, floor - 2.65f, BOSS_HP), homeX(x), floorY(floor) {
    body.w = 2.4f; body.h = 2.65f;
    atk = BOSS_ATK; def = BOSS_DEF;
}
void Warden::Reset() { *this = Warden(homeX,floorY); }
// 成员详讲 A2：用整数比较把 Boss 血量分成三个阶段。
int Warden::Phase() const {
    return hp * 3 <= maxHp ? 3 : hp * 3 <= maxHp * 2 ? 2 : 1;
}
const wchar_t* Warden::Tell() const {
    if (mode == Mode::Open) return L"护甲散热：现在能造成伤害";
    switch (move) {
    case Move::Charge: return returning ? L"折返预警：核心会再次横冲" : L"横冲预备：跳开或闪身穿过";
    case Move::GroundWave: return L"地面震荡：跳上平台躲波";
    case Move::Fan: return L"锁定弹幕：离开瞄准方向，或用脉冲清弹";
    case Move::Blast: return BlastWarning() ? L"爆裂预警：离开橙色标记或跳起" : L"熔核爆裂！";
    }
    return L"";
}
void Warden::MarkBlast(const TileMapView& map, float target, int phase) {
    constexpr float width = 4.4f, height = 1.90f, spacing = 4.8f;
    const float centers[] = {target, target - direction*spacing, target + direction*spacing};
    blastCount = 0;
    for (int i = 0; i < phase; ++i) {
        const float x = centers[i];
        if (SolidTile(map.at(static_cast<int>(x),static_cast<int>(floorY-0.5f)))) continue;
        blastZones[blastCount++] = {x-width/2, floorY-height, 0, 0, width, height, false};
    }
}
bool Warden::ApplyBlast(Player& player, const TileMapView& map) const {
    if (!blastStarted || !Alive()) return false;
    for (const auto& zone : BlastZones()) {
        const float center = zone.x+zone.w/2;
        if (Combat::Overlap(player.body,zone) &&
            Combat::LineClear(map,center,zone.y+zone.h-0.15f,
                              player.body.x+player.body.w/2,player.body.y+player.body.h/2))
            return player.Hurt(2,center);
    }
    return false;
}
void Warden::OnHit(int damage, int) {
    if (!Alive() || !Vulnerable()) return;
    hp = std::max(0, hp - damage);
    hurtTime = 0.17f; // Flash only. Player hits do not stop the boss state machine.
    if (!Alive()) for (auto& b : shots) b.active = false;
}
void Warden::Spawn(float x, float y, float vx, float vy, float length, float size, int attack) {
    for (auto& b : shots) {
        if (b.active) continue;
        b = {Body{x-size/2,y-size/2,vx,vy,size,size,false},true,length,attack};
        break;
    }
}
void Warden::UpdateShots(const TileMapView& m, float dt) {
    for (auto& b : shots) {
        if (!b.active) continue;
        const float vx = b.body.vx, vy = b.body.vy;
        const float x = b.body.x, y = b.body.y;
        MoveX(m,b.body,vx*dt);
        MoveY(m,b.body,vy*dt,false);
        b.remaining -= std::hypot(vx,vy)*dt;
        if (b.remaining <= 0 || b.body.vx != vx || b.body.vy != vy ||
            !Combat::LineClear(m,x + b.body.w/2,y + b.body.h/2,
                               b.body.x + b.body.w/2,b.body.y + b.body.h/2))
            b.active = false;
    }
}
void Warden::EnterWindow() {
    mode = Mode::Open;
    static constexpr float windows[] = {1.30f,1.10f,0.94f};
    timer = windows[Phase()-1];
    chargeActive = false;
    returning = false;
    body.vx = 0;
}
void Warden::Update(const Player& player, const TileMapView& map, float dt) {
    blastStarted = false;
    if (!Alive() || dt <= 0) return;
    UpdateShots(map,dt);
    hurtTime = std::max(0.0f,hurtTime-dt);
    timer -= dt;
    const int phase = Phase();
    const float x = body.x + body.w/2;
    const float y = body.y + body.h*0.43f;
    if (mode == Mode::Open) {
        // Start the combat when the player approaches. The entry pad is safe.
        if (timer > 0 || !player.Alive() || std::fabs(player.body.x-x) > 23) return;
        direction = player.body.x + player.body.w/2 < x ? -1 : 1;
        static constexpr Move early[] = {Move::Charge,Move::GroundWave,Move::Fan,Move::Blast};
        static constexpr Move late[] = {Move::Fan,Move::Charge,Move::Blast,Move::GroundWave,Move::Blast};
        move = phase == 1 ? early[turn % std::size(early)] : late[turn % std::size(late)];
        ++turn;
        aimAngle = std::atan2(player.body.y + player.body.h/2-y,player.body.x + player.body.w/2-x);
        mode = Mode::Tell;
        if (move == Move::Blast) {
            MarkBlast(map,player.body.x+player.body.w/2,phase);
            timer = 0.95f - 0.08f * (phase-1);
        } else timer = 0.72f - 0.10f * (phase-1);
        return;
    }
    if (mode == Mode::Tell) {
        if (timer > 0) return;
        mode = Mode::Strike;
        if (move == Move::Charge) {
            chargeActive = true;
            timer = returning ? 0.45f : 0.78f;
        } else if (move == Move::GroundWave) {
            const float ground = body.y + body.h;
            static constexpr float waveSpeeds[] = {14.5f,17.5f,19.5f};
            const float speed = waveSpeeds[phase-1];
            const int power = phase >= 2 ? atk+1 : atk;
            Spawn(x,ground-0.4f,-speed,0,44,0.63f,power);
            Spawn(x,ground-0.4f,speed,0,44,0.63f,power);
            if (phase == 3) {
                Spawn(x,ground-1.35f,-speed,0,25,0.45f,power);
                Spawn(x,ground-1.35f,speed,0,25,0.45f,power);
            }
            timer = 0.30f;
        } else if (move == Move::Blast) {
            blastStarted = true;
            timer = BlastDuration;
        } else {
            bursts = phase == 1 ? 1 : phase == 2 ? 2 : 3;
            burstDelay = 0;
            timer = 0.22f + bursts * 0.17f;
        }
        return;
    }
    if (move == Move::Charge) {
        body.vx = direction * (19.0f + phase * 2.5f);
        MoveX(map,body,body.vx*dt);
        if (body.vx == 0) timer = 0;
        if (timer <= 0 && phase == 3 && !returning) {
            returning = true;
            chargeActive = false;
            body.vx = 0;
            direction = -direction;
            mode = Mode::Tell;
            timer = 0.56f;
            return;
        }
    } else if (move == Move::Fan && bursts > 0) {
        burstDelay -= dt;
        if (burstDelay <= 0) {
            const int wings = phase == 3 ? 3 : 2;
            const float speed = 9.0f + 2.0f*phase;
            const int power = phase == 3 ? atk+1 : atk;
            for (int i=-wings;i<=wings;++i) {
                const float angle = aimAngle + i * 0.18f + (bursts % 2 == 0 ? 0.075f : 0);
                Spawn(x,y,std::cos(angle)*speed,std::sin(angle)*speed,33,0.28f,power);
            }
            --bursts; burstDelay = 0.17f;
        }
    }
    if (timer <= 0) EnterWindow();
}
```

