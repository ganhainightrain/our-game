// 由蒋铭臻完成。
#pragma once
#include "combat.h"

class PlayerSkills {
public:
    using BoltContact = bool (*)(const Body&, void*);
    Combat::Feedback Update(const Input&, const Player&, const TileMapView&,
                            Enemy* const* enemies, int count, float dt,
                            BoltContact trigger = nullptr, void* context = nullptr);
    const auto& Bolts() const { return bolts; }
    float BoltCooldown() const { return boltCooldown; }
    float PulseCooldown() const { return pulseCooldown; }
    float PulseRemaining() const { return pulseRemaining; }
    float PulseX() const { return pulseX; }
    float PulseY() const { return pulseY; }
    bool Fired() const { return fired; }
    bool Pulsed() const { return pulsed; }
private:
    std::array<Bullet, MAX_BULLETS> bolts{};
    float boltCooldown = 0, pulseCooldown = 0, pulseRemaining = 0;
    float pulseX = 0, pulseY = 0, fireBuffer = 0, pulseBuffer = 0;
    bool fired = false, pulsed = false;
};
