#include "enemy.h"
#include <algorithm>
#include <cmath>
Enemy::Enemy(float x, float y, int health) : hp(health), maxHp(health) {
    body = Body{x, y, 0, 0, 0.8f, 1.0f, false};
}
void Enemy::Reinforce() {
    if (reinforced) return;
    reinforced = true;
    maxHp += 2;
    if (Alive()) hp += 2;
}
Guard::Guard(float x, float y) : Walker(x, y) { hp = maxHp = 8; def = 1; }
bool Guard::BlocksBolt(float fromX) const {
    return hurtTime <= 0 && (fromX - (body.x + body.w / 2)) * direction >= 0;
}
int Charger::ContactPower() const {
    if (Reinforced() && charge > 0 && body.vx != 0) return atk + 2;
    return Enemy::ContactPower();
}
void Charger::Update(const Player& p, const TileMapView& m, float dt) {
    if (!Alive() || dt <= 0) return;
    if (UpdateHurt(m, dt, true)) { windup = charge = 0; recovery = 0.5f; return; }
    const float dist = p.body.x - body.x;
    if (windup > 0) {
        windup -= dt;
        if (windup <= 0) charge = 0.4f;
    } else if (recovery > 0) recovery -= dt;
    else if (charge <= 0 && p.Alive() && GroundProbe(m, body) &&
             std::fabs(dist) < 8 && std::fabs(p.body.y + p.body.h - body.y - body.h) < 1) {
        direction = dist >= 0 ? 1 : -1;
        windup = 0.38f;
    }
    body.vx = 0;
    if (charge > 0) {
        charge -= dt;
        Body lead = body;
        lead.x += direction * 0.3f;
        if (GroundProbe(m, lead)) {
            body.vx = direction * (Reinforced() ? 13.2f : 11.0f);
            MoveX(m, body, body.vx * dt);
        }
        if (body.vx == 0 || charge <= 0) { charge = 0; recovery = Reinforced() ? 0.72f : 0.8f; }
    }
    body.vy = std::min(MAX_FALL, body.vy + GRAVITY * dt);
    MoveY(m, body, body.vy * dt);
}
void Enemy::OnHit(int damage, int pushDirection) {
    if (!Alive() || damage <= 0) return;
    hp = std::max(0, hp - damage);
    hurtTime = ENEMY_STUN; body.vx = pushDirection * 6.0f; body.vy = -3;
}
bool Enemy::UpdateHurt(const TileMapView& m, float dt, bool gravity) {
    if (hurtTime <= 0) return false;
    hurtTime = std::max(0.0f, hurtTime - dt);
    if (gravity) body.vy = std::min(MAX_FALL, body.vy + GRAVITY * dt);
    MoveX(m, body, body.vx * dt); MoveY(m, body, body.vy * dt);
    body.vx *= 0.8f;
    return true;
}
void Walker::Update(const Player& p, const TileMapView& m, float dt) {
    if (!Alive() || dt <= 0 || UpdateHurt(m, dt, true)) return;
    body.onGround = GroundProbe(m, body);
    const float speed = Reinforced() ? WALK_SPEED * 1.25f : WALK_SPEED;
    const float chase = Reinforced() ? 7.2f : 6.0f;
    if (p.Alive() && std::fabs(p.body.y + p.body.h - body.y - body.h) < 1 &&
        std::fabs(p.body.x - body.x) < chase) direction = p.body.x > body.x ? 1 : -1;
    auto unsafe = [&](int dir) {
        Body probe = body;
        probe.x += dir * (speed * dt + 0.1f);
        return OverlapSolid(m, probe.x, probe.y, probe.w, probe.h) ||
               (body.onGround && !GroundProbe(m, probe));
    };
    if (unsafe(direction)) direction = -direction;
    body.vx = unsafe(direction) ? 0 : direction * speed;
    body.vy = std::min(MAX_FALL, body.vy + GRAVITY * dt);
    MoveX(m, body, body.vx * dt); MoveY(m, body, body.vy * dt);
}
Flyer::Flyer(float x, float y) : Enemy(x, y, FLYER_HP), baseY(y) {}
void Flyer::Update(const Player&, const TileMapView& m, float dt) {
    if (!Alive() || dt <= 0) return;
    if (UpdateHurt(m, dt, false)) { baseY = body.y; phase = 0; return; }
    phase = std::fmod(phase + dt, FLY_PERIOD);
    body.vx = direction * (Reinforced() ? FLY_SPEED * 1.20f : FLY_SPEED);
    MoveX(m, body, body.vx * dt);
    if (body.vx == 0) direction = -direction;
    const float target = baseY + std::sin(phase * 6.2831853f / FLY_PERIOD) * FLY_AMPLITUDE;
    body.vy = (target - body.y) / dt;
    MoveY(m, body, target - body.y, false); // Flyers pass through '=' only.
}
