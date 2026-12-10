#include "enemy.h"
#include "combat.h"
#include <algorithm>
#include <cmath>
void Shooter::Update(const Player& p, const TileMapView& m, float dt) {
    if (!Alive() || dt <= 0) return;
    // Fixed capacity: no allocations or container growth in Update.
    for (auto& b : bullets) {
        if (!b.active) continue;
        const float step = std::min(BULLET_SPEED * dt, b.remaining);
        const float oldX = b.body.x, oldY = b.body.y;
        const float dx = b.body.vx / BULLET_SPEED * step;
        const float dy = b.body.vy / BULLET_SPEED * step;
        MoveX(m, b.body, dx);
        MoveY(m, b.body, dy, false);
        b.remaining -= step;
        if (b.remaining <= 0 || (b.body.vx == 0 && b.body.vy == 0) ||
            !Combat::LineClear(m, oldX, oldY, b.body.x, b.body.y)) b.active = false;
        // Compare requested and actual displacement to detect either blocked axis.
        if (std::fabs(b.body.x - oldX - dx) > 0.001f ||
            std::fabs(b.body.y - oldY - dy) > 0.001f) b.active = false;
    }
    if (UpdateHurt(m, dt, true)) { windup = 0; cooldown = std::max(cooldown, 0.3f); return; }
    body.vy = std::min(MAX_FALL, body.vy + GRAVITY * dt);
    MoveY(m, body, body.vy * dt);
    cooldown = std::max(0.0f, cooldown - dt);
    const float sx = body.x + body.w / 2, sy = body.y + body.h / 2;
    const float px = p.body.x + p.body.w / 2, py = p.body.y + p.body.h / 2;
    const float dx = px - sx, dy = py - sy, distance = std::hypot(dx, dy);
    if (windup <= 0) {
        if (!p.Alive() || distance <= 0.001f || distance > BULLET_RANGE || cooldown > 0 ||
            !Combat::LineClear(m, sx, sy, px, py)) return;
        direction = dx >= 0 ? 1 : -1;
        aimX = dx / distance; aimY = dy / distance;
        windup = 0.32f;
        return;
    }
    windup -= dt;
    if (windup > 0) return;
    cooldown = SHOT_INTERVAL;
    for (auto& b : bullets) {
        if (b.active) continue;
        b.body = Body{sx - 0.1f, sy - 0.1f, aimX * BULLET_SPEED,
                      aimY * BULLET_SPEED, 0.2f, 0.2f, false};
        b.active = true; b.remaining = BULLET_RANGE;
        break;
    }
}
