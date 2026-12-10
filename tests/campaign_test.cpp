#include "test.h"
#include "campaign.h"
#include "skills.h"
#include "warden.h"
#include <algorithm>
#include <queue>
#include <set>
#include <utility>

namespace {
using namespace Campaign;
struct WorldView {
    WorldRows data = Terrain();
    std::array<const char*,WorldHeight> reads{};
    TileMapView map{WorldWidth,WorldHeight,reads.data()};
    explicit WorldView(const World& world) {
        world.ApplyCircuits(data);
        for (int y = 0; y < WorldHeight; ++y) reads[y] = data[y].data();
    }
};
Cell AtZone(int region, Cell local) { return Atlas()[region].ToWorld(local); }
Player At(Cell foot, AbilitySet abilities) {
    Player player;
    player.Reset(foot.x+0.1f,foot.y+1.0f-PLAYER_H);
    player.abilities=abilities;
    return player;
}
bool ClearAt(const TileMapView& map, Cell at) {
    const auto b = At(at,0).body;
    return !OverlapSolid(map,b.x,b.y,b.w,b.h) && GroundProbe(map,b);
}

// Try actual 60 Hz movement from resting positions. Actions are short runs, jumps,
// air jumps and dashes. Hazards are excluded, so success does not depend on tanking damage.
bool Route(const World& world, Cell from, Cell to) {
    const WorldView scene(world);
    const auto& map = scene.map;
    struct Node { float cost, x, y; bool operator<(const Node& other) const { return cost > other.cost; } };
    std::priority_queue<Node> queue;
    std::set<std::pair<int,int>> seen;
    const auto start = At(from,world.abilities).body;
    queue.push({0,start.x,start.y});
    int attempts=0;
    while (!queue.empty() && attempts++ < 2300) {
        const auto n=queue.top(); queue.pop();
        if(!seen.emplace(static_cast<int>(std::round(n.x*2)),static_cast<int>(std::round(n.y*2))).second)
            continue;
        for (int dir : {-1,0,1})
            for (int kind : {0,1,2,3})
                for (int run : {5,12,21,31,42}) {
                    if ((dir==0 && (kind==0 || kind==3)) || (kind==0 && run>21) ||
                        (kind==2 && !Has(world.abilities,Ability::AirJump)) ||
                        (kind==3 && (!Has(world.abilities,Ability::Dash) || run>12))) continue;
                    Player p;
                    p.abilities=world.abilities;
                    p.upgrades=world.upgrades;
                    p.Reset(n.x,n.y);
                    p.facing=dir<0 ? -1 : 1;
                    for (int i=0;i<95;++i) {
                        Input in;
                        in.left=dir<0 && i<run;
                        in.right=dir>0 && i<run;
                        in.jumpHeld=kind==1 || kind==2;
                        in.jumpPressed=in.jumpHeld && (i==0 || (kind==2 && i==17));
                        in.dashPressed=kind==3 && i==0;
                        p.Update(in,map,STEP);
                        if (TouchesTile(map,p.body,'^') ||
                            (!p.Dashing() && TouchesTile(map,p.body,'~'))) break;
                        if (NearFeet(p.body,to) && p.body.onGround) return true;
                        if (i >= run && p.body.onGround && std::fabs(p.body.vx)<0.01f) {
                            const auto key=std::pair{static_cast<int>(std::round(p.body.x*2)),
                                                     static_cast<int>(std::round(p.body.y*2))};
                            if (!seen.contains(key))
                                queue.push({std::fabs(p.body.x-to.x)+2*std::fabs(p.body.y+PLAYER_H-to.y-1),
                                            p.body.x,p.body.y});
                            break;
                        }
                    }
                }
    }
    std::cout << "unreachable room " << world.region+1 << " from " << from.x << ',' << from.y
              << " to " << to.x << ',' << to.y << " with " << static_cast<int>(world.abilities) << '\n';
    return false;
}

bool FireRelay(World& world, Cell aim, int expectZone) {
    WorldView scene(world);
    Player p = At(aim,world.abilities);
    Input in; in.fireHeld=true; in.aimY=-1;
    auto contact=[](const Body& b,void* w){return static_cast<World*>(w)->Bolt(b) != nullptr;};
    PlayerSkills skills;
    for (int i=0;i<48&&!world.IsLive(expectZone,0);++i)
        skills.Update(in,p,scene.map,nullptr,0,STEP,contact,&world);
    return world.IsLive(expectZone,0);
}
}

void CampaignTests() {
    World timed;
    CHECK(timed.TotalTime()==std::chrono::seconds::zero());
    timed.playedTime = std::chrono::milliseconds{83725};
    timed.deaths = 2;
    CHECK(timed.PenaltyTime()==std::chrono::seconds{20});
    CHECK(timed.TotalTime()==std::chrono::milliseconds{103725});

    World world;
    const WorldView fresh(world);
    for (int i=0;i<Rooms;++i) {
        const auto& room = Atlas()[i];
        CHECK(RegionAt(static_cast<float>(room.ToWorld(room.start).x),
                       static_cast<float>(room.ToWorld(room.start).y)) == i);
        CHECK(ClearAt(fresh.map,room.ToWorld(room.start)));
        if (room.station) CHECK(ClearAt(fresh.map,room.ToWorld(*room.station)));
        CHECK(room.enemies.size() <= MAX_ENEMIES && room.shards.size() <= 32);
        for (const auto& item : room.pickups) CHECK(ClearAt(fresh.map,room.ToWorld(item.at)));
    }
    for (const auto& row : fresh.data)
        CHECK(static_cast<int>(row.size())==WorldWidth && row.front()=='#' && row.back()=='#');
    CHECK(fresh.map.at(123,38)=='X');
    CHECK(RegionAt(static_cast<float>(BossCheckpoint.x),static_cast<float>(BossCheckpoint.y))==Archive);
    CHECK(ClearAt(fresh.map,BossCheckpoint));
    CHECK(!Atlas()[Core].station && Atlas()[Furnace].enemies.size()==16);
    CHECK(std::count_if(Atlas()[Furnace].enemies.begin(),Atlas()[Furnace].enemies.end(),
                       [](const Spawn& s) { return s.reinforced; }) == 12);
    CHECK(std::none_of(Atlas()[Hub].enemies.begin(),Atlas()[Hub].enemies.end(),
                       [](const Spawn& s) { return s.reinforced; }));
    CHECK(Route(world,AtZone(Hub,{9,15}),AtZone(Pump,{8,15})));
    CHECK(world.Enter(Pump) && !world.Enter(Pump));
    CHECK(Route(world,AtZone(Pump,{8,15}),AtZone(Pump,{39,15})));
    CHECK(world.NearbyPickup(At(AtZone(Pump,{37,15}),0).body,false)<0);
    CHECK(world.NearbyPickup(At(AtZone(Pump,{37,15}),0).body,true)==0);
    CHECK(world.NearbyPickup(At(AtZone(Pump,{37,14}),0).body,true)<0);
    {
        // The first broken flight has a 4-tile rise. A full single jump cannot reach it.
        auto p = At(AtZone(Pump,{53,15}),world.abilities);
        const float ground = p.body.y+p.body.h;
        float peak = ground;
        for (int i=0;i<60;++i) {
            Input in; in.jumpHeld=true; in.jumpPressed=i==0;
            p.Update(in,fresh.map,STEP);
            peak=std::min(peak,p.body.y+p.body.h);
        }
        CHECK(peak > ground-4);
    }
    CHECK(world.TakePickup(0) && Has(world.abilities,Ability::AirJump) && !world.TakePickup(0));
    CHECK(world.NearbyPickup(At(AtZone(Pump,{39,15}),0).body,true)<0);
    CHECK(Route(world,AtZone(Pump,{39,15}),{211,33}));
    CHECK(Route(world,{211,33},{209,29}));
    CHECK(Route(world,{209,29},{211,25}));
    CHECK(Route(world,{211,25},{210,21}));
    CHECK(Route(world,{210,21},{214,17}));
    CHECK(Route(world,{214,17},AtZone(Dome,{22,15})));
    world.Enter(Dome);
    CHECK(Route(world,AtZone(Dome,{22,15}),AtZone(Dome,{33,11})));
    CHECK(!FireRelay(world,AtZone(Dome,{51,15}),Dome));
    CHECK(world.TakePickup(0));
    CHECK(FireRelay(world,AtZone(Dome,{51,15}),Dome));
    CHECK(Route(world,AtZone(Dome,{33,11}),AtZone(Duct,{8,15})));

    world.Enter(Duct);
    CHECK(Route(world,AtZone(Duct,{8,15}),AtZone(Duct,{28,15})));
    {
        WorldView scene(world);
        Player p = At(AtZone(Duct,{38,15}),world.abilities);
        for (int i=0;i<40;++i) {
            Input in; in.right=true; in.dashPressed=i==0;
            p.Update(in,scene.map,STEP);
        }
        CHECK(p.body.x+p.body.w <= AtZone(Duct,{39,15}).x+0.01f);
    }
    CHECK(world.TakePickup(0) && Has(world.abilities,Ability::Dash));
    CHECK(Route(world,AtZone(Duct,{28,15}),AtZone(Duct,{48,12})));
    CHECK(Route(world,AtZone(Duct,{48,12}),{331,19}));
    CHECK(Route(world,{331,19},{334,31}));
    CHECK(Route(world,{334,31},{332,47}));
    CHECK(Route(world,{332,47},AtZone(Furnace,{99,15})));

    world.Enter(Furnace);
    CHECK(Route(world,AtZone(Furnace,{99,15}),AtZone(Furnace,{63,15})));
    CHECK(world.TakePickup(0) && world.abilities==AllAbilities);
    CHECK(Route(world,AtZone(Furnace,{63,15}),AtZone(Furnace,{36,15})));
    {
        WorldView scene(world);
        CHECK(!world.Pulse(scene.map,280,59,PULSE_RADIUS));
        CHECK(world.Pulse(scene.map,272,59,PULSE_RADIUS));
        CHECK(world.IsLive(Furnace,0));
        WorldView open(world);
        CHECK(open.map.at(123,38)=='.');
    }
    CHECK(Route(world,AtZone(Furnace,{36,15}),{217,55}));
    CHECK(Route(world,{217,55},{179,55}));
    CHECK(Route(world,{179,55},{152,56}));
    CHECK(Route(world,{152,56},{125,56}));
    CHECK(Route(world,{125,56},{129,52}));
    CHECK(Route(world,{129,52},{125,48}));
    CHECK(Route(world,{125,48},{129,44}));
    CHECK(Route(world,{129,44},{125,40}));
    CHECK(Route(world,{125,40},{116,37}));
    CHECK(Route(world,{116,37},AtZone(Archive,{58,15})));

    world.Enter(Archive);
    CHECK(Route(world,AtZone(Archive,{58,15}),AtZone(Archive,{34,15})));
    {
        WorldView scene(world);
        CHECK(scene.map.at(34,37)=='X');
        CHECK(world.Pulse(scene.map,38,37,PULSE_RADIUS));
        CHECK(world.IsLive(Archive,0));
    }
    CHECK(Route(world,AtZone(Archive,{34,15}),BossCheckpoint));
    CHECK(Route(world,BossCheckpoint,{23,40}));
    CHECK(Route(world,{23,40},AtZone(Core,{17,15})));

    World beforeUnlock;
    beforeUnlock.Enter(Cistern);
    CHECK(beforeUnlock.TakePickup(0) && beforeUnlock.TakePickup(1));
    CHECK(HasUpgrade(beforeUnlock.upgrades,Upgrade::Blade));
    beforeUnlock.Enter(Workshop);
    CHECK(!beforeUnlock.TakePickup(0) && !beforeUnlock.TakePickup(1));
    beforeUnlock.Enter(Relay);
    CHECK(!beforeUnlock.TakePickup(0) && beforeUnlock.TakePickup(1));
    beforeUnlock.Enter(Dome);
    CHECK(beforeUnlock.TakePickup(0));
    beforeUnlock.Enter(Workshop);
    CHECK(!beforeUnlock.TakePickup(0) && beforeUnlock.TakePickup(1));
    beforeUnlock.Enter(Duct);
    CHECK(beforeUnlock.TakePickup(0));
    beforeUnlock.Enter(Workshop);
    CHECK(beforeUnlock.TakePickup(0));
    beforeUnlock.Enter(Slag);
    const auto nearCapacitor = At(AtZone(Slag,{6,12}),beforeUnlock.abilities).body;
    CHECK(beforeUnlock.NearbyPickup(nearCapacitor,false)<0 && beforeUnlock.NearbyPickup(nearCapacitor,true)<0);
    CHECK(!beforeUnlock.TakePickup(0) && !beforeUnlock.TakePickup(1));
    beforeUnlock.Enter(Furnace);
    CHECK(beforeUnlock.TakePickup(0));
    beforeUnlock.Enter(Slag);
    CHECK(beforeUnlock.NearbyPickup(nearCapacitor,false)==0 && beforeUnlock.NearbyPickup(nearCapacitor,true)==0);
    CHECK(beforeUnlock.TakePickup(0) && beforeUnlock.TakePickup(1));

    // Each optional district is physically connected and its upgrades are one-time rewards.
    World bonus = world;
    bonus.Enter(Cistern);
    CHECK(Route(bonus,{186,35},{185,31}));
    CHECK(Route(bonus,{185,31},AtZone(Cistern,{39,15})));
    CHECK(Route(bonus,AtZone(Cistern,{39,15}),AtZone(Cistern,{13,11})));
    CHECK(Route(bonus,AtZone(Cistern,{13,11}),AtZone(Cistern,{6,15})));
    CHECK(Route(bonus,AtZone(Cistern,{39,15}),{186,35}));
    CHECK(bonus.TakePickup(0) && bonus.maxHp==world.maxHp+1 && !bonus.TakePickup(0));
    CHECK(bonus.TakePickup(1) && HasUpgrade(bonus.upgrades,Upgrade::Blade));

    bonus.Enter(Workshop);
    CHECK(Route(bonus,{323,12},{331,12}));
    CHECK(Route(bonus,{331,12},AtZone(Workshop,{4,15})));
    CHECK(Route(bonus,AtZone(Workshop,{4,15}),AtZone(Workshop,{23,10})));
    CHECK(Route(bonus,AtZone(Workshop,{23,10}),AtZone(Workshop,{35,15})));
    CHECK(Route(bonus,AtZone(Workshop,{35,15}),{342,11}));
    CHECK(bonus.TakePickup(0) && HasUpgrade(bonus.upgrades,Upgrade::DashCoil));
    CHECK(bonus.TakePickup(1) && HasUpgrade(bonus.upgrades,Upgrade::Lens));

    bonus.Enter(Relay);
    CHECK(Route(bonus,{328,27},AtZone(Relay,{43,15})));
    CHECK(Route(bonus,AtZone(Relay,{43,15}),AtZone(Relay,{16,11})));
    CHECK(Route(bonus,AtZone(Relay,{16,11}),AtZone(Relay,{5,15})));
    CHECK(Route(bonus,AtZone(Relay,{43,15}),{329,35}));
    CHECK(bonus.TakePickup(0) && HasUpgrade(bonus.upgrades,Upgrade::Emitter));
    CHECK(bonus.TakePickup(1) && bonus.maxHp==world.maxHp+2);

    bonus.Enter(Slag);
    CHECK(Route(bonus,{260,59},{252,76}));
    CHECK(Route(bonus,{252,76},AtZone(Slag,{19,15})));
    CHECK(Route(bonus,AtZone(Slag,{19,15}),AtZone(Slag,{6,12})));
    CHECK(Route(bonus,AtZone(Slag,{19,15}),AtZone(Slag,{40,10})));
    CHECK(Route(bonus,AtZone(Slag,{19,15}),{252,76}));
    CHECK(Route(bonus,{252,76},{260,59}));
    CHECK(bonus.TakePickup(0) && HasUpgrade(bonus.upgrades,Upgrade::Capacitor));
    CHECK(bonus.TakePickup(1) && HasUpgrade(bonus.upgrades,Upgrade::Resonator));
    const Player normal = At({90,37},AllAbilities);
    Player upgraded = normal;
    upgraded.upgrades = bonus.upgrades;
    CHECK(upgraded.DashDuration() > normal.DashDuration());
    CHECK(upgraded.BoltRange() > normal.BoltRange() && upgraded.BoltInterval() < normal.BoltInterval());
    CHECK(upgraded.MeleePower() == normal.MeleePower()+1);
    CHECK(upgraded.PulseRadius() > normal.PulseRadius() && upgraded.PulseInterval() < normal.PulseInterval());
    const auto dashDistance = [&](Player player) {
        const float start = player.body.x;
        Input dash;
        dash.dashPressed = true;
        player.Update(dash,fresh.map,STEP);
        dash.dashPressed = false;
        while (player.dashTime > 0.00001f) player.Update(dash,fresh.map,STEP);
        return player.body.x-start;
    };
    CHECK(std::fabs(dashDistance(normal)-4.5f)<0.02f);
    CHECK(std::fabs(dashDistance(upgraded)-6.75f)<0.02f);

    world.Enter(Core);
    const WorldView arena(world);
    Player p = At(AtZone(Core,{24,15}),AllAbilities);
    Warden boss(51,60);
    int tells=0, windows=0, phaseMask=0;
    bool sawArmor=false, sawProjectile=false, sawCharge=false;
    float oldX=boss.body.x;
    for(int i=0;i<4000&&boss.Alive();++i) {
        p.DebugSetPos(std::clamp(boss.body.x-3.2f,32.0f,65.0f),60-PLAYER_H);
        const bool oldTell=boss.Telegraph(), oldOpen=boss.Vulnerable();
        boss.Update(p,arena.map,STEP);
        phaseMask |= 1 << boss.Phase();
        if(boss.Telegraph()&&!oldTell) ++tells;
        if(boss.Vulnerable()&&!oldOpen) {
            ++windows;
            Combat::Feedback hit;
            for(int j=0;j<3&&boss.Alive();++j) hit.Hit(boss,4,1,Combat::ImpactKind::Slash);
        }
        if(!boss.Vulnerable()&&!sawArmor) {
            const int oldHp=boss.hp;
            Combat::Feedback hit;
            hit.Hit(boss,4,1,Combat::ImpactKind::Bolt);
            CHECK(boss.hp==oldHp && hit.hits==0);
            sawArmor=true;
        }
        sawCharge |= std::fabs(boss.body.x-oldX)>0.1f;
        oldX=boss.body.x;
        for(const auto& shot:boss.Projectiles()) sawProjectile |= shot.active;
    }
    CHECK(!boss.Alive() && tells>=5 && windows>=5 && phaseMask==14);
    CHECK(sawArmor && sawProjectile && sawCharge);
    world.bossDown=!boss.Alive();
    CHECK(world.bossDown && Route(world,AtZone(Core,{17,15}),RestartTerminal));
    boss.Reset();
    CHECK(boss.hp==BOSS_HP && boss.Phase()==1 && boss.body.x==51 && boss.Vulnerable() && !boss.Fighting());
    {
        Warden finale(51,60);
        finale.hp = BOSS_HP/3;
        const Player target = At(AtZone(Core,{30,15}),AllAbilities);
        int first = 0;
        bool warnedAgain = false, struckAgain = false;
        for (int i = 0; i < 900; ++i) {
            finale.Update(target,arena.map,STEP);
            const int arrow = finale.ChargeWarningDirection();
            if (first == 0) first = arrow;
            if (!warnedAgain && first != 0 && arrow == -first) {
                CHECK(!finale.Vulnerable() && finale.body.vx == 0);
                warnedAgain = true;
            }
            if (warnedAgain && finale.body.vx*first < 0) struckAgain = true;
            if (struckAgain && finale.Vulnerable()) break;
        }
        CHECK(warnedAgain && struckAgain && finale.Vulnerable());
    }
    for (int phase : {1,2}) {
        Warden wave(51,60);
        if (phase == 2) wave.hp = BOSS_HP/2;
        Player target = At(AtZone(Core,{30,15}),AllAbilities);
        bool hit = false;
        for (int i = 0; i < 1000 && !hit; ++i) {
            wave.Update(target,arena.map,STEP);
            for (const auto& shot : wave.Projectiles()) {
                if (!shot.active || shot.body.w < 0.6f || std::fabs(shot.body.x-wave.body.x)<4) continue;
                target.DebugSetPos(shot.body.x,60-PLAYER_H);
                Enemy* source[] = {&wave};
                hit = Combat::Resolve(target,source,1,arena.map).playerHurt;
                break;
            }
        }
        CHECK(hit && target.hp==target.maxHp-phase);
    }
    for (int phase : {1,2,3}) {
        Warden blast(51,60);
        blast.hp = phase == 1 ? BOSS_HP : phase == 2 ? BOSS_HP/2 : BOSS_HP/4;
        Player target = At(AtZone(Core,{31,15}),AllAbilities);
        bool warned = false, burst = false;
        for (int i = 0; i < 900 && !burst; ++i) {
            blast.Update(target,arena.map,STEP);
            if (!warned && blast.BlastWarning()) {
                warned = true;
                CHECK(static_cast<int>(blast.BlastZones().size())==phase);
                CHECK(!blast.ApplyBlast(target,arena.map));
                if (phase == 2) target.DebugSetPos(target.body.x+11,target.body.y);
                if (phase == 3) target.DebugSetPos(target.body.x,target.body.y-2.1f);
            }
            if (blast.BlastStarted()) {
                burst = true;
                CHECK(blast.ApplyBlast(target,arena.map) == (phase == 1));
                CHECK(target.hp == target.maxHp - (phase == 1 ? 2 : 0));
                blast.Update(target,arena.map,STEP);
                CHECK(!blast.ApplyBlast(target,arena.map));
            }
        }
        CHECK(warned && burst);
        blast.Reset();
        CHECK(blast.hp==BOSS_HP && blast.BlastZones().empty() && !blast.Blasting() && !blast.BlastWarning());
        CHECK(std::none_of(blast.Projectiles().begin(),blast.Projectiles().end(),
                           [](const Bullet& shot) { return shot.active; }));
    }
    Player idle = At(AtZone(Core,{30,15}),AllAbilities);
    Warden active(51,60);
    Enemy* pair[] = {&active};
    for(int i=0;i<1800 && idle.Alive();++i) {
        idle.Update({},arena.map,STEP);
        active.Update(idle,arena.map,STEP);
        active.ApplyBlast(idle,arena.map);
        Combat::Resolve(idle,pair,1,arena.map);
    }
    CHECK(!idle.Alive());
}
