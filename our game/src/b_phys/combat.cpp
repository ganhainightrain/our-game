#include "combat.h"
#include <algorithm>
#include <cmath>
namespace Combat {
int Damage(int attack, int defense) {
    if (attack <= 0) return 0;
    return std::max(1, attack - std::max(0, defense));
}
bool Overlap(const Body& a, const Body& b) {
    return AabbOverlap(a.x, a.y, a.w, a.h, b.x, b.y, b.w, b.h);
}
bool LineClear(const TileMapView& m, float x0, float y0, float x1, float y1) {
    // Grid DDA: visit every crossed solid tile, including long diagonal shots.
    int x = static_cast<int>(std::floor(x0)), y = static_cast<int>(std::floor(y0));
    const int endX = static_cast<int>(std::floor(x1)), endY = static_cast<int>(std::floor(y1));
    const float dx = x1 - x0, dy = y1 - y0;
    const int sx = dx >= 0 ? 1 : -1, sy = dy >= 0 ? 1 : -1;
    const float tx = dx == 0 ? 1e30f : std::fabs(1 / dx);
    const float ty = dy == 0 ? 1e30f : std::fabs(1 / dy);
    float nx = dx == 0 ? 1e30f : (dx > 0 ? x + 1 - x0 : x0 - x) * tx;
    float ny = dy == 0 ? 1e30f : (dy > 0 ? y + 1 - y0 : y0 - y) * ty;
    for (;;) {
        if (SolidTile(m.at(x, y))) return false;
        if (x == endX && y == endY) return true;
        if (y == endY || (x != endX && nx < ny)) { x += sx; nx += tx; }
        else if (x == endX || ny < nx) { y += sy; ny += ty; }
        else {
            if (SolidTile(m.at(x + sx, y)) || SolidTile(m.at(x, y + sy))) return false;
            x += sx; y += sy; nx += tx; ny += ty;
        }
    }
}
void Feedback::AddImpact(Impact impact) {
    if (impactCount < static_cast<int>(impacts.size())) impacts[impactCount++] = impact;
}
void Feedback::Hit(Enemy& e, int power, int direction, ImpactKind kind) {
    if (!e.Vulnerable()) {
        AddImpact({e.body.x + e.body.w / 2, e.body.y + e.body.h / 2, 0, ImpactKind::Block});
        return;
    }
    const int damage = std::min(e.hp, Damage(power, e.def));
    e.OnHit(damage, direction);
    ++hits;
    if (!e.Alive()) ++kills;
    AddImpact({e.body.x + e.body.w / 2, e.body.y + e.body.h / 2, damage, kind, !e.Alive()});
}
Feedback Resolve(Player& p, Enemy* const* enemies, int count, const TileMapView& m) {
    Feedback result;
    if (!p.Alive() || !enemies) return result;
    for (int i = 0; i < count; ++i) {
        Enemy* e = enemies[i];
        if (!e || !e->Alive()) continue;
        const Body hit = p.AttackBox();
        if (p.AttackActive() && e->lastAttack != p.AttackId() && Overlap(hit, e->body) &&
            LineClear(m, p.body.x + p.body.w / 2, hit.y + hit.h / 2,
                      e->body.x + e->body.w / 2, e->body.y + e->body.h / 2)) {
            e->lastAttack = p.AttackId();
            result.Hit(*e, p.MeleePower() + (p.Combo() == 2 ? 1 : 0), p.AttackFacing(), ImpactKind::Slash);
        }
    }
    for (int i = 0; i < count && p.Alive(); ++i) {
        Enemy* e = enemies[i];
        if (!e || !e->Alive()) continue;
        if (Overlap(p.body, e->body))
            result.playerHurt |= p.Hurt(Damage(e->ContactPower(), PLAYER_DEF), e->body.x + e->body.w / 2);
        for (auto& b : e->Projectiles()) {
            if (b.active && Overlap(p.body, b.body)) {
                const int attack = b.attackOverride > 0 ? b.attackOverride : e->ProjectilePower();
                result.playerHurt |= p.Hurt(Damage(attack, PLAYER_DEF), b.body.x);
                b.active = false;
            }
        }
    }
    if (result.hits || result.playerHurt) result.hitstop = HITSTOP;
    return result;
}
}
