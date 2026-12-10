#pragma once
#include "player.h"
#include "tuning.h"
#include <array>

struct Bullet {
    Body body;
    bool active = false;
    float remaining = 0;
};
class Enemy {
public:
    Body body;
    int hp, maxHp, atk = ENEMY_ATK, def = ENEMY_DEF;
    int direction = -1;
    float hurtTime = 0;
    std::uint64_t lastAttack = 0;
    Enemy(float x, float y, int health);
    virtual ~Enemy() = default;
    bool Alive() const { return hp > 0; }
    virtual char Glyph() const = 0;
    virtual bool Telegraph() const { return false; }
    virtual bool BlocksBolt(float) const { return false; }
    virtual void Update(const Player&, const TileMapView&, float dt) = 0;
    virtual void OnHit(int damage, int pushDirection);
protected:
    bool UpdateHurt(const TileMapView&, float dt, bool gravity);
};
class Walker : public Enemy {
public:
    Walker(float x, float y) : Enemy(x, y, WALKER_HP) {}
    char Glyph() const override { return 'g'; }
    void Update(const Player&, const TileMapView&, float dt) override;
};
class Guard final : public Walker {
public:
    Guard(float x, float y);
    char Glyph() const override { return 'b'; }
    bool BlocksBolt(float fromX) const override;
};
class Charger final : public Enemy {
public:
    Charger(float x, float y) : Enemy(x, y, 7) {}
    char Glyph() const override { return 'c'; }
    bool Telegraph() const override { return windup > 0; }
    void Update(const Player&, const TileMapView&, float dt) override;
private:
    float windup = 0, charge = 0, recovery = 0;
};
class Flyer final : public Enemy {
public:
    Flyer(float x, float y);
    char Glyph() const override { return 'f'; }
    void Update(const Player&, const TileMapView&, float dt) override;
private:
    float baseY, phase = 0;
};
class Shooter final : public Enemy {
public:
    Shooter(float x, float y) : Enemy(x, y, SHOOTER_HP) {}
    char Glyph() const override { return 's'; }
    bool Telegraph() const override { return windup > 0; }
    void Update(const Player&, const TileMapView&, float dt) override;
    std::array<Bullet, MAX_BULLETS> bullets{};
private:
    float cooldown = SHOT_INTERVAL;
    float windup = 0, aimX = 0, aimY = 0;
};
