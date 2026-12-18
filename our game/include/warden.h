// 由郭嘉通完成。
#pragma once
#include "enemy.h"

class Warden final : public Enemy {
public:
    Warden(float x, float floor);
    void Reset();
    char Glyph() const override { return 'B'; }
    void Update(const Player&, const TileMapView&, float dt) override;
    void OnHit(int damage, int pushDirection) override;
    bool Telegraph() const override { return mode == Mode::Tell; }
    bool Vulnerable() const override { return mode == Mode::Open; }
    int ContactPower() const override { return chargeActive ? 3 : atk; }
    std::span<Bullet> Projectiles() override { return shots; }
    int Phase() const;
    bool Fighting() const { return turn > 0; }
    const wchar_t* Tell() const;
    int ChargeWarningDirection() const { return mode == Mode::Tell && move == Move::Charge ? direction : 0; }
    bool BlastWarning() const { return mode == Mode::Tell && move == Move::Blast; }
    bool Blasting() const { return mode == Mode::Strike && move == Move::Blast; }
    bool BlastStarted() const { return blastStarted; }
    float BlastProgress() const { return 1.0f - timer / BlastDuration; }
    std::span<const Body> BlastZones() const { return {blastZones.data(), blastCount}; }
    bool ApplyBlast(Player&, const TileMapView&) const;
private:
    enum class Mode { Tell, Strike, Open };
    enum class Move { Charge, GroundWave, Fan, Blast };
    static constexpr float BlastDuration = 0.46f;
    float homeX, floorY;
    Mode mode = Mode::Open;
    Move move = Move::Charge;
    std::array<Bullet, 24> shots{};
    std::array<Body, 3> blastZones{};
    std::size_t blastCount = 0;
    float timer = 0.85f, aimAngle = 0;
    float burstDelay = 0;
    int turn = 0, bursts = 0;
    bool chargeActive = false, returning = false, blastStarted = false;
    void MarkBlast(const TileMapView&, float target, int phase);
    void Spawn(float x, float y, float vx, float vy, float length, float size, int attack);
    void UpdateShots(const TileMapView&, float dt);
    void EnterWindow();
};
