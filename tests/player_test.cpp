#include "test.h"
void PlayerTests() {
    TestMap data(100, 30); auto m = data.View();
    Player p; Input in;
    p.Reset(10, 27.2f); p.Update(in, m, STEP); CHECK(p.state == PState::Idle);
    in.right = true;
    for (int i = 0; i < 8; ++i) p.Update(in, m, STEP);
    CHECK(Near(p.body.vx, MAX_VX)); CHECK(p.state == PState::Run);
    in = {}; in.jumpPressed = in.jumpHeld = true;
    p.Update(in, m, STEP); CHECK(p.state == PState::Jump);
    CHECK(p.coyote == 0 && p.jumpBuf == 0);
    in.jumpPressed = false;
    float high = p.body.y;
    for (int i = 0; i < 45; ++i) { p.Update(in, m, STEP); high = std::min(high, p.body.y); }
    CHECK(high < 25); CHECK(p.body.onGround);
    p.Reset(10, 27.2f); in = {}; in.jumpPressed = in.jumpHeld = true;
    p.Update(in, m, STEP); in = {}; float low = p.body.y;
    for (int i = 0; i < 45; ++i) { p.Update(in, m, STEP); low = std::min(low, p.body.y); }
    CHECK(low > high + 1);
    // Coyote windows at 80 ms and 120 ms, after actual support removal.
    for (int delay : {4, 7}) {
        p.Reset(10, 27.2f); p.Update({}, m, STEP);
        p.body.y -= 2; p.body.onGround = false;
        for (int i = 0; i < delay; ++i) p.Update({}, m, STEP);
        in = {}; in.jumpPressed = in.jumpHeld = true; p.Update(in, m, STEP);
        CHECK(delay == 4 ? p.body.vy < 0 : p.body.vy >= 0);
    }
    p.Reset(10, 26.7f); p.body.vy = 10;
    in = {}; in.jumpPressed = in.jumpHeld = true; p.Update(in, m, STEP); in.jumpPressed = false;
    for (int i = 0; i < 3; ++i) p.Update(in, m, STEP);
    CHECK(p.body.vy < 0); // Buffered jump on landing.
    p.Reset(10, 20); in = {}; in.dashPressed = true;
    for (int i = 0; i < 9; ++i) {
        p.Update(in, m, STEP); in.dashPressed = false;
        CHECK(p.Invulnerable());
    }
    CHECK(Near(p.body.x - 10, 4.5f));
    p.Update({}, m, STEP); CHECK(!p.Dashing()); CHECK(std::fabs(p.body.vx) <= MAX_VX);
    CHECK(!p.Invulnerable()); CHECK(p.DashCooldown() > 0);
    p.Reset(10, 27.2f); CHECK(p.Hurt(1, 0)); CHECK(p.hp == 4);
    CHECK(!p.Hurt(1, 0)); CHECK(p.body.vx > 0); CHECK(p.state == PState::Hurt);
    for (int i = 0; i < 61; ++i) p.Update({}, m, STEP);
    CHECK(p.Hurt(1, 30)); CHECK(p.body.vx < 0);
    p.Reset(10, 27.2f); p.DebugGod(true); CHECK(!p.Hurt(100, 0)); p.DebugGod(false);
    CHECK(p.Hurt(100, 0)); CHECK(!p.Alive()); CHECK(p.state == PState::Dead);
    const float x = p.body.x; p.Update(in, m, STEP); CHECK(p.body.x == x);
    p.Reset(10,27.2f); CHECK(p.Alive()); CHECK(!p.Invulnerable());
    in = {}; in.attackPressed = true; p.Update(in, m, STEP); CHECK(!p.AttackActive());
    in = {}; p.Update(in, m, STEP); p.Update(in, m, STEP); CHECK(p.AttackActive());
    const auto serial = p.AttackId();
    for (int i = 0; i < 7; ++i) p.Update({}, m, STEP);
    in.attackPressed = true; p.Update(in,m,STEP);
    for (int i = 0; i < 6; ++i) p.Update({},m,STEP);
    CHECK(p.Combo() == 2); CHECK(p.AttackId() == serial + 1);
    for (int i = 0; i < 16; ++i) { in.attackPressed = true; p.Update(in,m,STEP); }
    CHECK(p.AttackId() <= serial + 2); // Two-stage chain, then a new attack.
    p.Reset(10,27.2f);
    in = {}; in.jumpPressed = in.jumpHeld = true;
    p.Update(in,m,STEP); CHECK(p.AirJumpReady());
    for (int i=0;i<12;++i) { in.jumpPressed=false; p.Update(in,m,STEP); }
    in.jumpPressed=true; p.Update(in,m,STEP);
    CHECK(p.TookAirJump() && !p.AirJumpReady());
    const float secondJumpVy=p.body.vy;
    p.Update(in,m,STEP);
    CHECK(!p.TookAirJump() && p.body.vy > secondJumpVy);
    p.Reset(10,27.2f);
    in={}; in.attackPressed=true; p.Update(in,m,STEP);
    in={}; in.left=true; p.Update(in,m,STEP); p.Update(in,m,STEP);
    CHECK(p.facing == -1 && p.AttackFacing() == 1 && p.AttackBox().x > p.body.x);
    in={}; in.attackPressed=true; p.Update(in,m,STEP);
    for (int i=0;i<12;++i) p.Update({},m,STEP);
    CHECK(p.Combo() == 2 && p.AttackFacing() == -1);
    for (int i=0;i<8;++i) p.Update({},m,STEP);
    in={}; in.dashPressed=true; p.Update(in,m,STEP);
    CHECK(p.Dashing() && p.AttackElapsed() < 0);
}
