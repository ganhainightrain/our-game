#include "warden.h"
#include "combat.h"
#include <algorithm>
#include <cmath>

Warden::Warden(float x, float floor) : Enemy(x, floor - 2.65f, BOSS_HP), homeX(x), floorY(floor) {
    body.w = 2.4f; body.h = 2.65f;
    atk = BOSS_ATK; def = BOSS_DEF;
}
void Warden::Reset() { *this = Warden(homeX,floorY); }
int Warden::Phase() const {
    return hp * 3 <= maxHp ? 3 : hp * 3 <= maxHp * 2 ? 2 : 1;
}
const wchar_t* Warden::Tell() const {
    if (mode == Mode::Open) return L"护甲散热：现在能造成伤害";
    switch (move) {
    case Move::Charge: return returning ? L"折返预警：核心会再次横冲" : L"横冲预备：跳开或闪身穿过";
    case Move::GroundWave: return L"地面震荡：跳上平台躲波";
    case Move::Fan: return L"锁定弹幕：离开瞄准方向，或用脉冲清弹";
    case Move::Blast: return BlastWarning() ? L"爆裂预警：离开橙色标记或跳起" : L"熔核爆裂！";
    }
    return L"";
}
void Warden::MarkBlast(const TileMapView& map, float target, int phase) {
    constexpr float width = 4.4f, height = 1.90f, spacing = 4.8f;
    const float centers[] = {target, target - direction*spacing, target + direction*spacing};
    blastCount = 0;
    for (int i = 0; i < phase; ++i) {
        const float x = centers[i];
        if (SolidTile(map.at(static_cast<int>(x),static_cast<int>(floorY-0.5f)))) continue;
        blastZones[blastCount++] = {x-width/2, floorY-height, 0, 0, width, height, false};
    }
}
bool Warden::ApplyBlast(Player& player, const TileMapView& map) const {
    if (!blastStarted || !Alive()) return false;
    for (const auto& zone : BlastZones()) {
        const float center = zone.x+zone.w/2;
        if (Combat::Overlap(player.body,zone) &&
            Combat::LineClear(map,center,zone.y+zone.h-0.15f,
                              player.body.x+player.body.w/2,player.body.y+player.body.h/2))
            return player.Hurt(2,center);
    }
    return false;
}
void Warden::OnHit(int damage, int) {
    if (!Alive() || !Vulnerable()) return;
    hp = std::max(0, hp - damage);
    hurtTime = 0.17f; // Flash only. Player hits do not stop the boss state machine.
    if (!Alive()) for (auto& b : shots) b.active = false;
}
void Warden::Spawn(float x, float y, float vx, float vy, float length, float size, int attack) {
    for (auto& b : shots) {
        if (b.active) continue;
        b = {Body{x-size/2,y-size/2,vx,vy,size,size,false},true,length,attack};
        break;
    }
}
void Warden::UpdateShots(const TileMapView& m, float dt) {
    for (auto& b : shots) {
        if (!b.active) continue;
        const float vx = b.body.vx, vy = b.body.vy;
        const float x = b.body.x, y = b.body.y;
        MoveX(m,b.body,vx*dt);
        MoveY(m,b.body,vy*dt,false);
        b.remaining -= std::hypot(vx,vy)*dt;
        if (b.remaining <= 0 || b.body.vx != vx || b.body.vy != vy ||
            !Combat::LineClear(m,x + b.body.w/2,y + b.body.h/2,
                               b.body.x + b.body.w/2,b.body.y + b.body.h/2))
            b.active = false;
    }
}
void Warden::EnterWindow() {
    mode = Mode::Open;
    static constexpr float windows[] = {1.30f,1.10f,0.94f};
    timer = windows[Phase()-1];
    chargeActive = false;
    returning = false;
    body.vx = 0;
}
void Warden::Update(const Player& player, const TileMapView& map, float dt) {
    blastStarted = false;
    if (!Alive() || dt <= 0) return;
    UpdateShots(map,dt);
    hurtTime = std::max(0.0f,hurtTime-dt);
    timer -= dt;
    const int phase = Phase();
    const float x = body.x + body.w/2;
    const float y = body.y + body.h*0.43f;
    if (mode == Mode::Open) {
        // Start the combat when the player approaches. The entry pad is safe.
        if (timer > 0 || !player.Alive() || std::fabs(player.body.x-x) > 23) return;
        direction = player.body.x + player.body.w/2 < x ? -1 : 1;
        static constexpr Move early[] = {Move::Charge,Move::GroundWave,Move::Fan,Move::Blast};
        static constexpr Move late[] = {Move::Fan,Move::Charge,Move::Blast,Move::GroundWave,Move::Blast};
        move = phase == 1 ? early[turn % std::size(early)] : late[turn % std::size(late)];
        ++turn;
        aimAngle = std::atan2(player.body.y + player.body.h/2-y,player.body.x + player.body.w/2-x);
        mode = Mode::Tell;
        if (move == Move::Blast) {
            MarkBlast(map,player.body.x+player.body.w/2,phase);
            timer = 0.95f - 0.08f * (phase-1);
        } else timer = 0.72f - 0.10f * (phase-1);
        return;
    }
    if (mode == Mode::Tell) {
        if (timer > 0) return;
        mode = Mode::Strike;
        if (move == Move::Charge) {
            chargeActive = true;
            timer = returning ? 0.45f : 0.78f;
        } else if (move == Move::GroundWave) {
            const float ground = body.y + body.h;
            static constexpr float waveSpeeds[] = {14.5f,17.5f,19.5f};
            const float speed = waveSpeeds[phase-1];
            const int power = phase >= 2 ? atk+1 : atk;
            Spawn(x,ground-0.4f,-speed,0,44,0.63f,power);
            Spawn(x,ground-0.4f,speed,0,44,0.63f,power);
            if (phase == 3) {
                Spawn(x,ground-1.35f,-speed,0,25,0.45f,power);
                Spawn(x,ground-1.35f,speed,0,25,0.45f,power);
            }
            timer = 0.30f;
        } else if (move == Move::Blast) {
            blastStarted = true;
            timer = BlastDuration;
        } else {
            bursts = phase == 1 ? 1 : phase == 2 ? 2 : 3;
            burstDelay = 0;
            timer = 0.22f + bursts * 0.17f;
        }
        return;
    }
    if (move == Move::Charge) {
        body.vx = direction * (19.0f + phase * 2.5f);
        MoveX(map,body,body.vx*dt);
        if (body.vx == 0) timer = 0;
        if (timer <= 0 && phase == 3 && !returning) {
            returning = true;
            chargeActive = false;
            body.vx = 0;
            direction = -direction;
            mode = Mode::Tell;
            timer = 0.56f;
            return;
        }
    } else if (move == Move::Fan && bursts > 0) {
        burstDelay -= dt;
        if (burstDelay <= 0) {
            const int wings = phase == 3 ? 3 : 2;
            const float speed = 9.0f + 2.0f*phase;
            const int power = phase == 3 ? atk+1 : atk;
            for (int i=-wings;i<=wings;++i) {
                const float angle = aimAngle + i * 0.18f + (bursts % 2 == 0 ? 0.075f : 0);
                Spawn(x,y,std::cos(angle)*speed,std::sin(angle)*speed,33,0.28f,power);
            }
            --bursts; burstDelay = 0.17f;
        }
    }
    if (timer <= 0) EnterWindow();
}
