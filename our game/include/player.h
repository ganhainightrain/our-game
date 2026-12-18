// 由蒋铭臻完成。
#pragma once
#include "physics.h"
#include "abilities.h"
#include "tuning.h"
#include <cstdint>
struct Input {
    bool left = false, right = false;
    bool jumpHeld = false, jumpPressed = false;
    bool dashPressed = false, attackPressed = false;
    bool fireHeld = false, firePressed = false, pulsePressed = false;
    int aimY = 0;
};
enum class PState { Idle, Run, Jump, Fall, Dash, Attack, Hurt, Dead };
struct Player {
    Body body;
    int facing = 1;
    bool dashing = false;
    float dashTime = 0, dashCd = 0, invuln = 0, coyote = 0, jumpBuf = 0;
    bool jumpHeldLast = false;
    int hp = 5, maxHp = 5, gems = 0;
    PState state = PState::Idle;
    AbilitySet abilities = AllAbilities;
    UpgradeSet upgrades = 0;
    Player();
    void Update(const Input&, const TileMapView&, float dt);
    bool Hurt(int damage, float fromX);
    void Reset(float x, float y);
    bool Alive() const { return hp > 0; }
    bool Dashing() const { return dashing; }
    bool Invulnerable() const { return god || invuln > 0; }
    float DashCooldown() const { return dashCd; }
    float DashDuration() const { return HasUpgrade(upgrades,Upgrade::DashCoil) ? 0.225f : DASH_TIME; }
    float BoltRange() const { return HasUpgrade(upgrades,Upgrade::Lens) ? 19.0f : BOLT_RANGE; }
    float BoltInterval() const { return HasUpgrade(upgrades,Upgrade::Emitter) ? 0.18f : BOLT_CD; }
    float PulseRadius() const { return HasUpgrade(upgrades,Upgrade::Resonator) ? 4.7f : PULSE_RADIUS; }
    float PulseInterval() const { return HasUpgrade(upgrades,Upgrade::Capacitor) ? 2.2f : PULSE_CD; }
    int MeleePower() const { return PLAYER_ATK + HasUpgrade(upgrades,Upgrade::Blade); }
    bool AttackActive() const;
    float AttackElapsed() const;
    int AttackFacing() const { return attackTime > 0 ? attackFacing : facing; }
    bool AirJumpReady() const { return airJumpReady; }
    bool TookAirJump() const { return tookAirJump; }
    bool CanCast() const { return Alive() && hurtTime <= 0 && !dashing && !AttackActive(); }
    Body AttackBox() const;
    std::uint64_t AttackId() const { return attackId; }
    int Combo() const { return combo; }
    void DebugGod(bool enabled) { god = enabled; }
    void DebugNoclip(bool enabled) { debugNoclip = enabled; }
    void DebugSetHp(int value) {
        if (value <= 0) return;
        if (value > maxHp) maxHp = value;
        hp = value;
    }
    void DebugSetPos(float x, float y);
private:
    float hurtTime = 0, attackTime = 0;
    int combo = 0;
    int attackFacing = 1;
    float dashBuffer = 0, attackBuffer = 0;
    bool airJumpReady = false, tookAirJump = false;
    bool comboQueued = false, god = false, debugNoclip = false;
    std::uint64_t attackId = 0;
    void StartAttack(int stage);
    void UpdateState();
};
const char* PlayerStateName(PState);
