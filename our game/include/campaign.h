// 由郭嘉通完成。
#pragma once
#include "abilities.h"
#include "physics.h"
#include <array>
#include <chrono>
#include <optional>
#include <string>
#include <vector>

namespace Campaign {
constexpr int Height = 18, Rooms = 11;
constexpr int WorldWidth = 398, WorldHeight = 86;
struct Cell { int x, y; };
enum Region { Hub, Pump, Dome, Duct, Furnace, Archive, Core, Cistern, Workshop, Relay, Slag };
enum class Trigger { Bolt, Pulse };
struct Pickup { Cell at; Ability ability{}; Upgrade upgrade = Upgrade::Vitality; };
struct StoryPanel { const wchar_t* title = nullptr; std::array<const wchar_t*, 4> lines{}; };
struct Circuit { Cell at; Trigger trigger; char barrier; int column; const wchar_t* label; };
struct Spawn { char kind; Cell at; bool reinforced = false; };
struct Room {
    Cell origin;
    int width;
    const wchar_t* name;
    const wchar_t* journal;
    Cell start;
    std::optional<Cell> station;
    Cell log;
    std::array<std::string, Height> rows;
    std::vector<Pickup> pickups;
    std::vector<Circuit> circuits;
    std::vector<Spawn> enemies;
    std::vector<Cell> shards;

    Cell ToWorld(Cell local) const { return {origin.x + local.x, origin.y + local.y}; }
};
using WorldRows = std::array<std::string, WorldHeight>;
const std::array<Room, Rooms>& Atlas();
const WorldRows& Terrain();
int RegionAt(float x, float y);
const StoryPanel& Chapter(int region);
const StoryPanel& EndingStory();
const wchar_t* PickupName(const Pickup&);
const wchar_t* PickupHint(const Pickup&);
bool NearFeet(const Body&, Cell, float reach = 1.30f);
bool TouchesTile(const TileMapView&, const Body&, char);
constexpr Cell RestartTerminal{65,59};
constexpr Cell BossCheckpoint{29,37};

class World {
public:
    int region = Hub;
    Cell checkpoint{};
    AbilitySet abilities = 0;
    UpgradeSet upgrades = 0;
    int maxHp = 5, shardCount = 0, deaths = 0;
    std::chrono::steady_clock::duration playedTime{};
    bool bossDown = false;

    std::chrono::seconds PenaltyTime() const { return std::chrono::seconds{10} * deaths; }
    std::chrono::steady_clock::duration TotalTime() const { return playedTime + PenaltyTime(); }
    const Room& Here() const { return Atlas()[region]; }
    bool Enter(int id);
    bool Visited(int id) const { return book[id].visited; }
    const wchar_t* Objective() const;
    bool HasShard(int id, int index) const;
    void TakeShard(int id, int index);
    bool CanTakePickup(int id, int index) const;
    int NearbyPickup(const Body&, bool interact) const;
    bool TakePickup(int index);
    bool IsLive(int id, int index) const;
    const wchar_t* Bolt(const Body&);
    const wchar_t* Pulse(const TileMapView&, float x, float y, float radius);
    void ApplyCircuits(WorldRows&) const;
private:
    struct Progress { bool visited = false; unsigned shards = 0, items = 0, lit = 0; };
    std::array<Progress, Rooms> book{};
};
}
