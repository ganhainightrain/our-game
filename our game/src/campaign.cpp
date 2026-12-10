#include "campaign.h"
#include "combat.h"
#include <cmath>

namespace Campaign {
namespace {
Room RoomBase(Cell origin, int width, const wchar_t* name, const wchar_t* journal,
              Cell start, std::optional<Cell> station, Cell log) {
    Room room{origin,width,name,journal,start,station,log};
    for (int y = 0; y < Height; ++y) {
        room.rows[y] = std::string(width, y == 0 || y >= 16 ? '#' : '.');
        room.rows[y].front() = room.rows[y].back() = '#';
    }
    return room;
}
template<class Rows>
void Fill(Rows& rows, int x0, int y0, int x1, int y1, char tile) {
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x)
            rows[y][x] = tile;
}
void Ledge(Room& r, int y, int left, int right) { Fill(r.rows,left,y,right,y,'='); }
void Shelf(Room& r, int y, int left, int right) { Fill(r.rows,left,y,right,15,'#'); }

// A fan throat, shutter or rubble pile spans only the open space beneath a ceiling.
void Throat(Room& r, int left, int right, int roof, int obstacle, char tile, int width = 1) {
    Fill(r.rows,left,1,right,roof,'#');
    Fill(r.rows,obstacle,roof+1,obstacle+width-1,15,tile);
}
void Shaft(WorldRows& rows, int left, int right, int top, int bottom, int lastLedge) {
    Fill(rows,left,top,right,bottom,'.');
    for (int y = lastLedge, step = 0; y >= top+3; y -= 4, ++step) {
        const int middle = (left + right) / 2;
        const int x0 = step % 2 == 0 ? left : middle - 2;
        const int x1 = step % 2 == 0 ? middle + 2 : right;
        Fill(rows,x0,y,x1,y,'=');
    }
}
constexpr int ReturnLeft = 119, ReturnRight = 132, ReturnHatch = 38;
}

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

int RegionAt(float x, float y) {
    for (int id = 0; id < Rooms; ++id) {
        const auto& room = Atlas()[id];
        if (x >= room.origin.x && x < room.origin.x + room.width &&
            y >= room.origin.y && y < room.origin.y + Height) return id;
    }
    return -1;
}
const StoryPanel& Chapter(int id) {
    static constexpr StoryPanel panels[] = {
        {L"雾里的灯塔", {L"林岚的声音从对讲机里断断续续传来。", L"桥东还有五个人没回来。他们看不见岸。", L"你带上维修灯，从配电站进入城下。"}},
        {L"泵声未停", {L"泵还在抽水，通往上层的梯子却断了。", L"检修员把最后一枚升跃线圈留在泵台后。", L"沿右边竖管上去，就能找到灯塔的信号线。"}},
        {L"被丢掉的信号", {L"接收机里传来三下敲击，循环了许多遍。", L"灯塔把求救记作噪声，卷闸也跟着落下。", L"还好风机在用备用电，能从检修道绕过去。"}},
        {L"还在转的叶轮", {L"林岚：那三下是我敲的。现在终于有人听见了。", L"卷闸后只剩风机在转。拿上相位驱动穿过去。", L"沿井底下到铸炉，备用回路也许还能用。"}},
        {L"炉火余温", {L"铸炉停了很久。工人留下的饭盒还摆在窗边。", L"回水管被炉渣埋住，热气把新的裂缝撑开了。", L"震松炉渣，顺回水廊向西，可以回到配电站。"}},
        {L"失踪的五个名字", {L"档案把五个人划进了已撤离的名单。", L"你给林岚回话，让他们再敲三下，别离开桥。", L"旧电缆井通往核心。那里还有一台手动复位机。"}},
        {L"还没回家的人", {L"核心报出同一句话：城区无人，维持熄灯。", L"对讲机里传来三下金属敲击。林岚还守在桥边。", L"熄掉核心的巡防，让它再听一次。"}},
        {L"水线上的记号", {L"高过水位的墙上，有人刻了最后一盏灯的位置。", L"收好的备用零件还在井台后面。"}},
        {L"没交班的工坊", {L"扳手和螺钉按大小排好了，值班人却再没回来。", L"工作台留下了一组长行程线圈和一枚远焦透镜。"}},
        {L"给下一班留下的电", {L"继电间的灯还亮着一半。电池盒贴着手写便条。", L"给后来的人。修完这条线，请顺手把灯打开。"}},
        {L"炉底的回声", {L"你从炉膛下到熔渣仓，听到了桥边敲击的回声。", L"炉工为传递这一点声音，留下了更大的共振环。"}}
    };
    static_assert(std::size(panels) == Rooms);
    return panels[id];
}
const StoryPanel& EndingStory() {
    static constexpr StoryPanel ending{L"灯塔重新亮了", {
        L"你把那三下敲击送回接收机，手动重启了灯塔。",
        L"林岚：桥东看见灯了。五个人都在，正在过桥。",
        L"过了很久，对讲机又响了一次。那是他们在道谢。"
    }};
    return ending;
}
const wchar_t* PickupName(const Pickup& item) {
    switch (item.ability) {
    case Ability::AirJump: return L"升跃线圈";
    case Ability::Bolt: return L"微光发射器";
    case Ability::Dash: return L"相位驱动";
    case Ability::Pulse: return L"共振模组";
    default: break;
    }
    switch (item.upgrade) {
    case Upgrade::DashCoil: return L"长行程线圈";
    case Upgrade::Lens: return L"远焦透镜";
    case Upgrade::Blade: return L"斩刃配重";
    case Upgrade::Resonator: return L"共振环";
    case Upgrade::Capacitor: return L"快充电容";
    case Upgrade::Emitter: return L"连发晶体";
    case Upgrade::Vitality: return L"生命电容";
    }
    return L"";
}
const wchar_t* PickupHint(const Pickup& item) {
    switch (item.ability) {
    case Ability::AirJump: return L"获得二段跳。空中再按空格，登上右侧断梯。";
    case Ability::Bolt: return L"获得微光弹。到感应灯下，按 W + L 向上点亮。";
    case Ability::Dash: return L"获得闪身冲刺。贴近风机口，面朝前方按 K。";
    case Ability::Pulse: return L"获得震荡脉冲。靠近裂缝的共振点按 F。";
    default: break;
    }
    switch (item.upgrade) {
    case Upgrade::DashCoil: return L"长行程线圈：冲刺时间和距离增加 50%。";
    case Upgrade::Lens: return L"远焦透镜：微光弹射程增加 5 格。";
    case Upgrade::Blade: return L"斩刃配重：近战每击伤害增加 1。";
    case Upgrade::Resonator: return L"共振环：脉冲半径增加到 4.7 格。";
    case Upgrade::Capacitor: return L"快充电容：脉冲冷却缩短到 2.2 秒。";
    case Upgrade::Emitter: return L"连发晶体：微光弹发射间隔缩短到 0.18 秒。";
    case Upgrade::Vitality: return L"取得生命电容。生命上限增加 1。";
    }
    return L"";
}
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
}
