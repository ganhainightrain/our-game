# 《终端骑士》B 组 · 蒋铭臻 · 物理与战斗

从角色用的矩形与速度读起，接着追一次空格和一次 J，最后对照光弹与敌人。每个代码块连续摘录同一文件的一段源码，按正文中的执行顺序分层理解。

本篇有 **5 个连续源码段，共 467 行**。摘录包含原文件中的空行和注释，引用位置按当前工作区标注。验收时按登记表说明实际贡献。

[返回四人验收手册](终端骑士_四人代码验收手册.md)

## 源码目录

| 顺序 | 连续源码 | 行数 |
| --- | --- | ---: |
| 1 | 整套矩形碰撞与平台判定 | 67 |
| 2 | 完整玩家状态、输入缓冲与动作更新 | 134 |
| 3 | 命中条件、伤害数值与单次挥刀去重 | 76 |
| 4 | 远程光弹、震荡脉冲与命中回调 | 102 |
| 5 | 同一敌人接口如何支持多种移动与攻击 | 88 |

## 1 整套矩形碰撞与平台判定

源码位于第 5 至 71 行。 [physics.cpp](../our%20game/src/physics.cpp#L5)

### 按执行顺序读

1. `Cell` 将浮点格坐标向下取整，`SKIN` 是很小的边界容差，防止刚贴边的角色被当作已经进入墙内。
2. `OverlapSolid` 查角色覆盖的每个地图格，`GroundProbe` 只看脚底附近。还在上升或已经深入平台时不会在这里判站稳。
3. `MoveX` 先算目标位置，然后按移动方向扫过夹在旧位置与目标之间的列。命中实心格就把身体顶回边缘并清掉水平速度。冲刺允许穿过指定的相位幕。
4. `MoveY` 同样按方向扫掠。向下遇到单向平台时，还检查移动前的脚底是否位于平台上方。向上时只查实心格。
5. `AabbOverlap` 是另一类判断，用来对两个矩形做交叠检查。横竖必须同时有重叠，边碰边不算。

### 用例子检查结果

平台的上表面在 y=12，角色高度 1.8，下落命中后角色顶部是 10.2、竖向速度为 0。用 `--room 2 -tp 49 8 -god`，关剧情后开启 F4 可查看落地。

### 验收追问

现场画角色左上角和脚底。说明数组里先写行 y，再写列 x，和物理中先算水平位移、再算垂直位移是不同的问题。

### 连续源码

```cpp
// 源码详解（B 第 1 段）由蒋铭臻完成。碰撞实现由 AI 生成或辅助改写。
namespace {
constexpr float SKIN = 0.001f;
int Cell(float x) { return static_cast<int>(std::floor(x)); }
}
bool OverlapSolid(const TileMapView& m, float x, float y, float w, float h) {
    if (w <= 0 || h <= 0) return false;
    for (int ty = Cell(y + SKIN); ty <= Cell(y + h - SKIN); ++ty)
        for (int tx = Cell(x + SKIN); tx <= Cell(x + w - SKIN); ++tx)
            if (SolidTile(m.at(tx, ty))) return true;
    return false;
}
bool GroundProbe(const TileMapView& m, const Body& b) {
    if (b.vy < 0 || b.w <= 0 || b.h <= 0) return false;
    const float bottom = b.y + b.h;
    const int row = Cell(bottom + 0.05f);
    if (bottom > row + SKIN) return false; // No grounding inside one-way tiles.
    for (int x = Cell(b.x + SKIN); x <= Cell(b.x + b.w - SKIN); ++x)
        if (SolidTile(m.at(x, row)) || m.at(x, row) == '=') return true;
    return false;
}
void MoveX(const TileMapView& m, Body& b, float dx, bool phaseCurtain) {
    if (!std::isfinite(dx) || dx == 0) return;
    const float target = b.x + dx;
    const int top = Cell(b.y + SKIN), bottom = Cell(b.y + b.h - SKIN);
    const auto blocked = [&](int x, int y) {
        const char tile = m.at(x, y);
        return SolidTile(tile) && !(phaseCurtain && tile == '~');
    };
    if (dx > 0) {
        for (int x = Cell(b.x + b.w - SKIN); x <= Cell(target + b.w - SKIN); ++x)
            for (int y = top; y <= bottom; ++y)
                if (blocked(x, y)) { b.x = x - b.w; b.vx = 0; return; }
    } else {
        for (int x = Cell(b.x + SKIN); x >= Cell(target + SKIN); --x)
            for (int y = top; y <= bottom; ++y)
                if (blocked(x, y)) { b.x = static_cast<float>(x + 1); b.vx = 0; return; }
    }
    b.x = target;
}
// 成员详讲 B3：下落扫掠命中平台后，贴住平台上表面并清零落速。
void MoveY(const TileMapView& m, Body& b, float dy, bool oneWayAllowed) {
    if (!std::isfinite(dy) || dy == 0) return;
    const float target = b.y + dy, prevBottom = b.y + b.h;
    const int left = Cell(b.x + SKIN), right = Cell(b.x + b.w - SKIN);
    b.onGround = false;
    if (dy > 0) {
        for (int y = Cell(prevBottom - SKIN); y <= Cell(target + b.h - SKIN); ++y)
            for (int x = left; x <= right; ++x) {
                const char c = m.at(x, y);
                if (SolidTile(c) || (oneWayAllowed && c == '=' && prevBottom <= y + SKIN)) {
                    b.y = y - b.h; b.vy = 0; b.onGround = true; return;
                }
            }
    } else {
        for (int y = Cell(b.y + SKIN); y >= Cell(target + SKIN); --y)
            for (int x = left; x <= right; ++x)
                if (SolidTile(m.at(x, y))) { b.y = static_cast<float>(y + 1); b.vy = 0; return; }
    }
    b.y = target;
}
// 成员详讲 B2：水平和竖直投影均有交叠时，两个矩形才重叠。
bool AabbOverlap(float ax, float ay, float aw, float ah,
                 float bx, float by, float bw, float bh) {
    return aw > 0 && ah > 0 && bw > 0 && bh > 0 &&
           ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}
```


## 2 完整玩家状态、输入缓冲与动作更新

源码位于第 7 至 140 行。 [player.cpp](../our%20game/src/b_phys/player.cpp#L7)

### 按执行顺序读

1. `Reset` 重新初始化身体、生命和动作计时；`DebugSetPos` 修改位置并清除移动速度，调试定位时不会把旧速度带过去。
2. `StartAttack` 建立当前刀次、面向与新攻击序号。 `AttackActive` 只在刀的有效时间内返回真；`AttackBox` 用面向决定攻击框在角色左侧还是右侧。
3. `Hurt` 在有效受击后扣血、刷新无敌、清缓冲，并按攻击来源设置击退方向。
4. `Update` 开始时缩短冷却，查询脚底，更新土狼窗口和跳跃缓冲。普通跳消耗地面起跳机会，已解锁者拿到一次空中跳机会。
5. 冲刺分支设定速度、相位墙通行与持续时间。普通运动分支施加重力，先调用 `MoveX` 再调用 `MoveY`。刚落地还有跳跃缓冲时可以接上起跳。
6. 攻击时间结束时，如果第一刀已排队第二刀，就调用 `StartAttack(2)`。最后按死亡、受击、冲刺、空中或地面速度等条件决定角色状态。

### 用例子检查结果

从泵房拿到二段跳后，第一次空格进入普通起跳分支，松开再按触发空中跳。记录 `jumpBuf`、`airJumpReady`、`body.vy` 如何变化。

### 验收追问

老师问「改冲刺距离」时，用速度乘持续时间算出基础 4.5 格、强化 6.75 格，再指出撞墙会提前停止。

### 连续源码

```cpp
// 源码详解（B 第 2 段）由蒋铭臻完成。实现代码由 AI 生成。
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
    // Attack serial stays monotonic across respawns; enemies may survive.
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
    dt = std::min(dt, STEP); // Caller owns the fixed-step accumulator.
    invuln = Tick(invuln, dt); dashCd = Tick(dashCd, dt); hurtTime = Tick(hurtTime, dt);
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
        // 成员详讲 B4：普通起跳准备空中跳，空中再次起跳时消耗机会。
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
```


## 3 命中条件、伤害数值与单次挥刀去重

源码位于第 7 至 82 行。 [combat.cpp](../our%20game/src/b_phys/combat.cpp#L7)

### 按执行顺序读

1. `Damage` 处理攻防与保底。`Overlap` 把两种实体统一变成矩形判断。`LineClear` 沿起点到终点扫描地图格，判断墙有没有挡住命中。
2. `Feedback::Hit` 先检查目标是否可受击。护甲有效时登记格挡反馈，可受击时才计算伤害、记录命中与击杀。
3. `Resolve` 第一次遍历处理玩家近战。敌人存着最后一次已结算的攻击编号，匹配时跳过。攻击有效帧、矩形重叠与视线都成立才处理命中。
4. 第二次遍历处理敌人碰撞和弹丸。弹丸命中后清除有效标记；强化攻击或具有专属攻击值的弹丸走对应数值。
5. 返回的 `Feedback` 供主循环生成粒子与命中停顿。角色和画面不需要再算一遍伤害。

### 用例子检查结果

假设这刀编号 7、敌人记录 6。首次命中写成 7，下一帧编号相同就跳过，即使攻击还在有效帧内。攻击 3、玩家防御 1 的弹丸会扣 2。

### 验收追问

若老师问为什么刀能打多个敌人，指出每个敌人都各有一个 `lastAttack` 记录，同一序号对不同敌人分别判断。

### 连续源码

```cpp
// 源码详解（B 第 3 段）由蒋铭臻完成。实现代码由 AI 生成。
// 成员详讲 B1：正攻击先扣防御，实际伤害的下限是 1。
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
        // 成员详讲 B5：验证有效帧、攻击序号、重叠和视线，再结算命中。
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
```


## 4 远程光弹、震荡脉冲与命中回调

源码位于第 7 至 108 行。 [skills.cpp](../our%20game/src/b_phys/skills.cpp#L7)

### 按执行顺序读

1. 开始先推进技能时间与按钮缓冲。角色没解锁相应能力时，输入不会排进技能触发缓冲。
2. 脉冲分支先设冷却与中心，再遍历敌人和敌方弹丸。按半径与视线判断目标，命中反馈由统一战斗接口生成，符合条件的敌方弹丸被清掉。
3. 光弹分支寻找闲置槽，计算横向或竖向速度，写入活动标记与射程。后半段对同一弹丸做短步推进。
4. 光弹撞墙或命中敌人时生成对应反馈；如果机关回调先处理了弹丸，这枚弹丸就不再继续。把机关作为回调接进来后，技能可以用于战役或普通关卡。

### 用例子检查结果

发一枚向上光弹时，`vx=0`、`vy<0`。跟踪活动槽与剩余射程。命中穹顶继电器时，从 `trigger` 跳到世界的 `Bolt`。

### 验收追问

当导师问脉冲能否穿墙，指出判断中同时要满足半径与 `LineClear`。

### 连续源码

```cpp
// 源码详解（B 第 4 段）由蒋铭臻完成。实现代码由 AI 生成。
Combat::Feedback PlayerSkills::Update(const Input& input, const Player& player, const TileMapView& map,
                                      Enemy* const* enemies, int count, float dt,
                                      BoltContact trigger, void* context) {
    using Combat::ImpactKind;
    Combat::Feedback result;
    fired = pulsed = false;
    if (!player.Alive() || dt <= 0) return result;
    auto advance = [dt](float& timer) { timer = std::max(0.0f, timer - dt); };
    advance(boltCooldown);
    advance(pulseCooldown);
    advance(pulseRemaining);
    advance(fireBuffer);
    advance(pulseBuffer);
    if (input.firePressed && Has(player.abilities, Ability::Bolt)) fireBuffer = ACTION_BUFFER;
    if (input.pulsePressed && Has(player.abilities, Ability::Pulse) && pulseCooldown <= ACTION_BUFFER)
        pulseBuffer = ACTION_BUFFER;

    const float x = player.body.x + player.body.w / 2;
    const float y = player.body.y + 1.27f;
    if (player.CanCast() && pulseBuffer > 0 && pulseCooldown <= 0) {
        pulseBuffer = 0;
        pulsed = true;
        pulseCooldown = player.PulseInterval();
        pulseRemaining = PULSE_TIME;
        pulseX = x;
        pulseY = y;
        for (int i = 0; i < count; ++i) {
            auto* enemy = enemies[i];
            if (!enemy || !enemy->Alive()) continue;
            const float dx = enemy->body.x + enemy->body.w / 2 - x;
            const float dy = enemy->body.y + enemy->body.h / 2 - y;
            if (std::hypot(dx, dy) <= player.PulseRadius() && Combat::LineClear(map, x, y, x + dx, y + dy))
                result.Hit(*enemy, 4, dx >= 0 ? 1 : -1, ImpactKind::Pulse);
        }
        // A pulse can clear incoming bolts even if it does not hit their caster.
        for (int i = 0; i < count; ++i) {
            auto* enemy = enemies[i];
            if (!enemy || !enemy->Alive()) continue;
            for (auto& shot : enemy->Projectiles()) {
                if (!shot.active) continue;
                const float bx = shot.body.x + shot.body.w / 2;
                const float by = shot.body.y + shot.body.h / 2;
                if (std::hypot(bx - x, by - y) <= player.PulseRadius() && Combat::LineClear(map, x, y, bx, by)) {
                    shot.active = false;
                    result.AddImpact({bx, by, 0, ImpactKind::Block});
                }
            }
        }
        if (result.impactCount > 0) result.hitstop = HITSTOP;
    } else if (Has(player.abilities, Ability::Bolt) && player.CanCast() &&
               boltCooldown <= 0 && (input.fireHeld || fireBuffer > 0)) {
        for (auto& bolt : bolts) {
            if (bolt.active) continue;
            const float vx = input.aimY == 0 ? player.facing * BOLT_SPEED : 0;
            const float vy = input.aimY == 0 ? 0 : std::copysign(BOLT_SPEED, static_cast<float>(input.aimY));
            bolt = {Body{x - 0.11f, y - 0.11f, vx, vy, 0.22f, 0.22f, false}, true, player.BoltRange()};
            boltCooldown = player.BoltInterval();
            fireBuffer = 0;
            fired = true;
            break;
        }
    }
    for (auto& bolt : bolts) {
        if (!bolt.active) continue;
        float travel = std::min(bolt.remaining, BOLT_SPEED * dt);
        while (bolt.active && travel > 0.0001f) {
            const float step = std::min(travel, 0.18f);
            travel -= step;
            bolt.remaining -= step;
            Body& b = bolt.body;
            const float vx = b.vx, vy = b.vy;
            const float fromX = b.x + b.w / 2;
            MoveX(map, b, vx / BOLT_SPEED * step);
            MoveY(map, b, vy / BOLT_SPEED * step, false);
            const float cx = b.x + b.w / 2, cy = b.y + b.h / 2;
            if (vx != b.vx || vy != b.vy) {
                result.AddImpact({cx, cy, 0, ImpactKind::Wall});
                bolt.active = false;
                break;
            }
            if (trigger && trigger(b, context)) {
                result.AddImpact({cx, cy, 0, ImpactKind::Bolt});
                bolt.active = false;
                break;
            }
            for (int i = 0; i < count; ++i) {
                auto* enemy = enemies[i];
                if (!enemy || !enemy->Alive() || !Combat::Overlap(b, enemy->body)) continue;
                if (enemy->BlocksBolt(fromX)) result.AddImpact({cx, cy, 0, ImpactKind::Block});
                else {
                    const int direction = vx != 0 ? (vx > 0 ? 1 : -1) : player.facing;
                    result.Hit(*enemy, 2, direction, ImpactKind::Bolt);
                }
                bolt.active = false;
                break;
            }
        }
        if (bolt.remaining <= 0.0001f) bolt.active = false;
    }
    return result;
}
```


## 5 同一敌人接口如何支持多种移动与攻击

源码位于第 6 至 93 行。 [enemy.cpp](../our%20game/src/b_phys/enemy.cpp#L6)

### 按执行顺序读

1. `Enemy` 给各类敌人共享身体、生命和攻击数据。`Reinforce` 修改基础数值并记下强化状态，避免重复增加。
2. `Charger` 有准备、冲锋、恢复。检测到合适距离的目标才准备攻击，冲锋将结束时再进入恢复。
3. `OnHit` 扣生命并登记硬直。`UpdateHurt` 在硬直期间用击退速度推进身体，恢复后子类才继续正常行为。
4. `Walker` 用前方支撑和实墙判断能不能走；`Flyer` 在横移的同时用周期函数计算上下飞行位置。两者都通过同一 `Update` 接口被主循环调用。

### 用例子检查结果

用 F2 显示一个巡逻怪与飞行怪的判定框，观察巡逻怪在平台边缘转向，飞行怪持续上下摆动。

### 验收追问

准备说明 `Enemy::Update` 使用虚函数，使主循环按真实对象类型运行对应逻辑。

### 连续源码

```cpp
// 源码详解（B 第 5 段）由蒋铭臻完成。实现代码由 AI 生成。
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
```

