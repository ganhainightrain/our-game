#pragma once
#include "enemy.h"
namespace Combat {
// Deterministic baseline from the manual; no global random state.
int Damage(int attack, int defense);
bool Overlap(const Body&, const Body&);
bool LineClear(const TileMapView&, float x0, float y0, float x1, float y1);
enum class ImpactKind { Slash, Bolt, Pulse, Block, Wall };
struct Impact {
    float x, y;
    int damage;
    ImpactKind kind;
    bool killed = false;
};
struct Feedback {
    float hitstop = 0;
    int hits = 0, kills = 0;
    bool playerHurt = false;
    std::array<Impact, MAX_ENEMIES + MAX_BULLETS> impacts{};
    int impactCount = 0;
    void Hit(Enemy& enemy, int power, int direction, ImpactKind kind);
    void AddImpact(Impact impact);
};
// Enemy objects must stay at stable addresses during a fight.
Feedback Resolve(Player&, Enemy* const* enemies, int count, const TileMapView&);
}
