// 由蒋铭臻完成。
#include "player.h"
#include "tuning.h"
#include <algorithm>
#include <cmath>
namespace {
float Tick(float t, float dt) {
    const float remaining = t - dt;
    return remaining > 0.000001f ? remaining : 0.0f;
}
}
Player::Player() { Reset(2, 2); }
void Player::Reset(float x, float y) {
    body = Body{x, y, 0, 0, PLAYER_W, PLAYER_H, false};
    hp = maxHp; facing = 1; dashing = false;
    dashTime = dashCd = invuln = coyote = jumpBuf = hurtTime = attackTime = 0;
    jumpHeldLast = comboQueued = false; combo = 0;
    airJumpReady = tookAirJump = false;
    dashBuffer = attackBuffer = 0;
    state = PState::Idle;
}
void Player::DebugSetPos(float x, float y) {
    body.x = x; body.y = y; body.vx = body.vy = 0; body.onGround = false;
    coyote = jumpBuf = 0;
    airJumpReady = false;
}
void Player::StartAttack(int stage) {
    combo = stage; attackTime = ATK_TOTAL; comboQueued = false;
    attackFacing = facing;
    body.vx = facing * (stage == 1 ? 5.0f : 8.0f);
    ++attackId;
}
float Player::AttackElapsed() const { return attackTime > 0 ? ATK_TOTAL - attackTime : -1.0f; }
bool Player::AttackActive() const {
    const float elapsed = ATK_TOTAL - attackTime;
    return Alive() && attackTime > 0 && elapsed + 0.00001f >= ATK_WINDUP &&
           elapsed < ATK_WINDUP + ATK_ACTIVE - 0.00001f;
}
Body Player::AttackBox() const {
    const float reach = ATK_REACH + (combo == 2 ? 0.35f : 0.0f);
    const float edge = AttackFacing() > 0 ? body.x + body.w : body.x - reach;
    return Body{edge, body.y + 0.25f, 0, 0, reach, 1.35f, false};
}
bool Player::Hurt(int damage, float fromX) {
    if (!Alive() || Invulnerable() || damage <= 0) return false;
    hp = std::max(0, hp - damage); invuln = INVULN; hurtTime = HURT_TIME;
    dashing = false; dashTime = attackTime = jumpBuf = coyote = 0; comboQueued = false;
    dashBuffer = attackBuffer = 0;
    body.vx = fromX < body.x + body.w * 0.5f ? 8.0f : -8.0f;
    body.vy = -6; body.onGround = false; UpdateState(); return true;
}
void Player::Update(const Input& in, const TileMapView& m, float dt) {
    tookAirJump = false;
    if (!std::isfinite(dt) || dt <= 0 || !Alive()) { UpdateState(); return; }
    dt = std::min(dt, STEP);
    invuln = Tick(invuln, dt); dashCd = Tick(dashCd, dt); hurtTime = Tick(hurtTime, dt);
    if (debugNoclip) {
        // 调试穿墙：不计算重力和碰撞，A/D 横移，W/S 上下飞。
        const int dir = static_cast<int>(in.right) - static_cast<int>(in.left);
        body.vx = dir * MAX_VX;
        body.vy = -in.aimY * MAX_VX;
        body.x += body.vx * dt;
        body.y += body.vy * dt;
        body.onGround = false;
        dashing = false; dashTime = 0;
        jumpHeldLast = in.jumpHeld; UpdateState(); return;
    }
    if (dashing && dashTime <= 0.00001f) { dashing = false; body.vx = facing * MAX_VX; }
    body.onGround = GroundProbe(m, body);
    if (body.onGround) airJumpReady = false;
    coyote = body.onGround ? COYOTE : Tick(coyote, dt);
    jumpBuf = in.jumpPressed ? JUMP_BUF : Tick(jumpBuf, dt);
    dashBuffer = in.dashPressed && Has(abilities, Ability::Dash) ? ACTION_BUFFER : Tick(dashBuffer, dt);
    attackBuffer = in.attackPressed ? ACTION_BUFFER : Tick(attackBuffer, dt);
    if (hurtTime <= 0 && !dashing) {
        const int dir = static_cast<int>(in.right) - static_cast<int>(in.left);
        if (dir) {
            facing = dir;
            const float accel = dir * body.vx < 0 ? TURN_ACCEL : ACC_X;
            body.vx += dir * accel * (body.onGround ? 1.0f : AIR_CTRL) * dt;
        } else {
            const float friction = body.onGround ? FRICTION : AIR_FRICTION;
            const float speed = std::max(0.0f, std::fabs(body.vx) - friction * dt);
            body.vx = std::copysign(speed, body.vx);
        }
        body.vx = std::clamp(body.vx, -MAX_VX, MAX_VX);
        if (jumpBuf > 0 && coyote > 0) {
            body.vy = -JUMP_V; jumpBuf = coyote = 0; body.onGround = false;
            airJumpReady = Has(abilities, Ability::AirJump);
        } else if (in.jumpPressed && airJumpReady) {
            body.vy = -AIR_JUMP_V; jumpBuf = 0;
            airJumpReady = false; tookAirJump = true;
        }
        if (!in.jumpHeld && body.vy < CUT_VY) body.vy = CUT_VY;
        if (dashBuffer > 0 && dashCd <= 0 &&
            (attackTime <= 0 || AttackElapsed() >= ATK_WINDUP + ATK_ACTIVE - 0.00001f)) {
            attackTime = attackBuffer = dashBuffer = 0; comboQueued = false;
            dashing = true; dashTime = DashDuration(); dashCd = DASH_CD;
            invuln = std::max(invuln, dashTime); body.vy = 0;
        }
        if (attackBuffer > 0 && !dashing) {
            if (attackTime <= 0) { StartAttack(1); attackBuffer = 0; }
            else if (combo == 1 && AttackElapsed() >= COMBO_BUFFER_START) {
                comboQueued = true; attackBuffer = 0;
            } else if (combo == 2) attackBuffer = 0;
        }
    }
    if (dashing) {
        body.vx = facing * DASH_SPEED;
        MoveX(m, body, body.vx * std::min(dt, dashTime), Has(abilities, Ability::Dash));
        dashTime = Tick(dashTime, dt);
        if (body.vx == 0) { dashTime = 0; dashing = false; }
    } else {
        body.vy = std::min(MAX_FALL, body.vy + GRAVITY * dt);
        MoveX(m, body, body.vx * dt); MoveY(m, body, body.vy * dt);
        if (body.onGround && jumpBuf > 0 && hurtTime <= 0) {
            body.vy = in.jumpHeld ? -JUMP_V : CUT_VY;
            body.onGround = false; coyote = jumpBuf = 0;
            airJumpReady = Has(abilities, Ability::AirJump);
        }
    }
    if (attackTime > 0) {
        attackTime = Tick(attackTime, dt);
        if (attackTime < 0.00001f) {
            attackTime = 0;
            if (comboQueued) StartAttack(2);
        }
    }
    jumpHeldLast = in.jumpHeld; UpdateState();
}
void Player::UpdateState() {
    if (!Alive()) state = PState::Dead;
    else if (hurtTime > 0) state = PState::Hurt;
    else if (dashing) state = PState::Dash;
    else if (attackTime > 0) state = PState::Attack;
    else if (!body.onGround) state = body.vy < 0 ? PState::Jump : PState::Fall;
    else state = std::fabs(body.vx) > 0.5f ? PState::Run : PState::Idle;
}
const char* PlayerStateName(PState s) {
    switch (s) {
    case PState::Idle: return "Idle"; case PState::Run: return "Run";
    case PState::Jump: return "Jump"; case PState::Fall: return "Fall";
    case PState::Dash: return "Dash"; case PState::Attack: return "Attack";
    case PState::Hurt: return "Hurt"; case PState::Dead: return "Dead";
    }
    return "Unknown";
}
