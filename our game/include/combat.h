// 由蒋铭臻完成。
#pragma once
#include "enemy.h"
namespace Combat {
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
Feedback Resolve(Player&, Enemy* const* enemies, int count, const TileMapView&);
}
