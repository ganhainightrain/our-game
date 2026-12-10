#include "test.h"
#include "skills.h"
#include <chrono>
void CombatTests() {
    CHECK(Combat::Damage(3,1) == 2); CHECK(Combat::Damage(3,4) == 1);
    CHECK(Combat::Damage(0,0) == 0);
    TestMap data; auto m = data.View(); Player p; p.Reset(5,17.2f);
    Walker e(6.2f,18); Enemy* list[]{&e}; Input in; in.attackPressed = true;
    p.Update(in,m,STEP); p.Update({},m,STEP); p.Update({},m,STEP);
    auto feedback = Combat::Resolve(p,list,1,m);
    CHECK(feedback.hits == 1); CHECK(e.hp == 3); CHECK(Near(feedback.hitstop,HITSTOP));
    Combat::Resolve(p,list,1,m); CHECK(e.hp == 3); // Never multi-hit within active frames.
    e.OnHit(100,1); const float deadX = e.body.x;
    e.Update(p,m,STEP); CHECK(e.body.x == deadX);
    CHECK(Combat::Resolve(p,list,1,m).hits == 0);
    p.Reset(5,17.2f); p.facing = -1; CHECK(p.AttackBox().x < p.body.x);
    data.cells[17][8] = '#'; data.cells[18][8] = '#'; m = data.View();
    CHECK(!Combat::LineClear(m,5,17.5f,10,17.5f));
    CHECK(Combat::LineClear(m,5,16,10,16));
    Shooter shooter(10,18); p.Reset(5,17.2f);
    for (int i=0;i<120;++i) shooter.Update(p,m,STEP);
    int bullets=0; for(const auto& b:shooter.bullets) bullets+=b.active;
    CHECK(bullets == 0); // Wall occludes shooting.
    data.cells[17][8] = data.cells[18][8] = '.'; m=data.View();
    shooter.Update(p,m,STEP);
    CHECK(shooter.Telegraph());
    for (int i=0;i<18;++i) shooter.Update(p,m,STEP);
    CHECK(shooter.Telegraph());
    for (int i=0;i<3;++i) shooter.Update(p,m,STEP);
    bullets=0;
    for(const auto& b:shooter.bullets) bullets+=b.active;
    CHECK(bullets == 1);
    for(int i=0;i<300;++i) shooter.Update(p,m,STEP);
    bullets=0; for(const auto& b:shooter.bullets) bullets+=b.active;
    CHECK(bullets <= MAX_BULLETS);
    // Projectiles are consumed on contact, including dash invulnerability.
    Shooter touch(20,18); Enemy* touchList[]{&touch};
    p.Reset(5,17.2f);
    touch.bullets[0].active=true; touch.bullets[0].body=p.body;
    CHECK(Combat::Resolve(p,touchList,1,m).playerHurt); CHECK(p.hp==4);
    CHECK(!touch.bullets[0].active);
    touch.bullets[0].active=true; touch.bullets[0].body=p.body;
    CHECK(!Combat::Resolve(p,touchList,1,m).playerHurt); CHECK(p.hp==4);
    p.Reset(5,17.2f); in={}; in.dashPressed=true; p.Update(in,m,STEP);
    touch.bullets[0].active=true; touch.bullets[0].body=p.body;
    CHECK(!Combat::Resolve(p,touchList,1,m).playerHurt); CHECK(p.hp==5);
    // A diagonal projectile must vanish as soon as either swept axis hits a wall.
    data.cells[17][8]='#'; m=data.View();
    auto& shot=touch.bullets[0];
    shot.active=true; shot.remaining=8;
    shot.body=Body{7.75f,17.5f,4.24264f,-4.24264f,.2f,.2f,false};
    touch.Update(p,m,STEP); CHECK(!shot.active);
    data.cells[17][8]='.'; m=data.View();
    shot.active=true; shot.remaining=.01f;
    shot.body=Body{12,15,6,0,.2f,.2f,false};
    touch.Update(p,m,STEP); CHECK(!shot.active);
    for(int x=12;x<25;++x) data.cells[12][x]='=';
    m=data.View(); Walker ledge(15,11); p.Reset(2,17.2f);
    for(int i=0;i<1200;++i) ledge.Update(p,m,STEP);
    CHECK(Near(ledge.body.y,11)); CHECK(ledge.body.x >= 12 && ledge.body.x+ledge.body.w <=25);
    Flyer flyer(10,7); float minY=7,maxY=7;
    for(int i=0;i<240;++i) {
        flyer.Update(p,m,STEP); minY=std::min(minY,flyer.body.y); maxY=std::max(maxY,flyer.body.y);
        if(OverlapSolid(m,flyer.body.x,flyer.body.y,flyer.body.w,flyer.body.h)) { CHECK(false); break; }
    }
    CHECK(maxY-minY>2.9f);
    CHECK(!OverlapSolid(m,flyer.body.x,flyer.body.y,flyer.body.w,flyer.body.h));

    PlayerSkills skills;
    p.Reset(5,17.2f); Guard guard(8,18); Enemy* guards[]{&guard};
    in = {}; in.firePressed = true;
    CHECK(skills.Update(in,p,m,guards,1,STEP).hits == 0);
    CHECK(skills.Fired()); CHECK(skills.BoltCooldown() > 0);
    bool blocked = false;
    for (int i=0;i<18;++i) {
        const auto f = skills.Update({},p,m,guards,1,STEP);
        if (f.impactCount) blocked |= f.impacts[0].kind == Combat::ImpactKind::Block;
    }
    CHECK(blocked && guard.hp == guard.maxHp);
    guard.direction = 1;
    skills.Update(in,p,m,guards,1,STEP);
    for (int i=0;i<18;++i) skills.Update({},p,m,guards,1,STEP);
    CHECK(guard.hp == guard.maxHp - 1);
    Walker above(5,14);
    Enemy* targets[]{&above};
    in.aimY = -1;
    skills.Update(in,p,m,targets,1,STEP);
    for (int i=0;i<16;++i) skills.Update({},p,m,targets,1,STEP);
    CHECK(above.hp == above.maxHp - 2);
    Walker back(3,18), hidden(8,18);
    Shooter far(12,18);
    far.bullets[0] = {Body{6,18,0,0,.2f,.2f,false},true,4};
    data.cells[18][7]='#'; m=data.View();
    Enemy* around[]{&hidden,&back,&far};
    in={}; in.pulsePressed=true;
    auto pulse = skills.Update(in,p,m,around,3,STEP);
    CHECK(pulse.hits == 1 && back.hp == back.maxHp - 4);
    CHECK(hidden.hp == hidden.maxHp && !far.bullets[0].active);
    CHECK(skills.PulseCooldown() > 2.9f);
    CHECK(skills.Update(in,p,m,around,3,STEP).hits == 0);
    data.cells[18][7]='.'; m=data.View();
    Charger charger(10,18);
    charger.Update(p,m,STEP); CHECK(charger.Telegraph());
    const float chargeStart = charger.body.x;
    for (int i=0;i<12;++i) charger.Update(p,m,STEP);
    CHECK(Near(chargeStart, charger.body.x));
    for (int i=0;i<24;++i) charger.Update(p,m,STEP);
    CHECK(charger.body.x < chargeStart - 1);

    TestMap lateData;
    const auto lateMap = lateData.View();
    Player target;
    target.Reset(5,17.2f);
    Shooter standard(10,18), reinforced(10,18);
    reinforced.Reinforce();
    reinforced.Reinforce();
    CHECK(reinforced.hp == standard.hp+2 && reinforced.hp==reinforced.maxHp);
    const auto shotInterval = [&](Shooter& enemy) {
        int first = -1;
        bool observed = false;
        for (int frame = 0; frame < 250; ++frame) {
            const bool warning = enemy.Telegraph();
            enemy.Update(target,lateMap,STEP);
            observed |= enemy.Telegraph();
            if (!warning || enemy.Telegraph()) continue;
            if (first < 0) first = frame;
            else return observed ? frame-first : 0;
        }
        return 0;
    };
    const int standardInterval = shotInterval(standard);
    const int reinforcedInterval = shotInterval(reinforced);
    CHECK(reinforcedInterval > 0 && standardInterval-reinforcedInterval >= 17);
    reinforced.bullets[0] = {target.body,true,1};
    Enemy* firing[]{&reinforced};
    CHECK(Combat::Resolve(target,firing,1,lateMap).playerHurt && target.hp==target.maxHp-2);
    target.Reset(5,17.2f);
    Charger eliteCharge(10,18);
    eliteCharge.Reinforce();
    eliteCharge.Update(target,lateMap,STEP);
    CHECK(eliteCharge.Telegraph() && eliteCharge.ContactPower()==ENEMY_ATK);
    for (int i=0;i<30 && eliteCharge.Telegraph();++i) eliteCharge.Update(target,lateMap,STEP);
    CHECK(eliteCharge.body.vx < -11);
    target.DebugSetPos(eliteCharge.body.x,17.2f);
    Enemy* charging[]{&eliteCharge};
    CHECK(Combat::Resolve(target,charging,1,lateMap).playerHurt && target.hp==target.maxHp-2);
    target.Reset(17,17.2f);
    Walker earlyPatrol(10,18), latePatrol(10,18);
    latePatrol.Reinforce();
    earlyPatrol.Update(target,lateMap,STEP);
    latePatrol.Update(target,lateMap,STEP);
    CHECK(earlyPatrol.body.vx < 0 && latePatrol.body.vx > WALK_SPEED);

    // Deterministic 20-minute simulation and bounded enemy updates.
    Walker a(15,18), b(15,18); Flyer f(20,5); Shooter s(30,18);
    const auto start=std::chrono::steady_clock::now();
    for(int i=0;i<72000;++i) {
        a.Update(p,m,STEP); b.Update(p,m,STEP); f.Update(p,m,STEP); s.Update(p,m,STEP);
    }
    CHECK(a.body.x == b.body.x && a.body.y == b.body.y);
    CHECK(std::isfinite(f.body.x) && std::isfinite(f.body.y));
    CHECK(!OverlapSolid(m,a.body.x,a.body.y,a.body.w,a.body.h));
    std::cout << "20-minute simulation: " <<
        std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count() / 72000
        << " ms/frame (four enemies, debug build)\n";
}
