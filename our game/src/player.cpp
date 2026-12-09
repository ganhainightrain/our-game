// =====================================================================
//  player.cpp —— 玩家手感（B 部分）的最小实现
//
//  【负责人】B
//  【说明】  这个文件是 **A 补的占位实现**：player.h 里只声明了
//            Player() / Player::Update()，但没有对应的 .cpp，链接时会报
//            "无法解析的外部符号 Player::Player / Player::Update"，
//            整台机器就差这一个螺丝。
//            B 同学可以直接用这份覆盖掉，也可以照着自己的手感参数重写，
//            A 的 RunGame() 只调用 Update()，不关心里面怎么算。
//
//  读这个文件的顺序：
//    ① 先看 Update 里那 7 个步骤的注释 —— 这就是一个平台跳跃角色的全部流程
//    ② 再看每个步骤为什么用 tuning.h 里的那个常数（数字是 B 调出来的）
//
//  依赖：
//    physics.h —— OverlapSolid / GroundProbe / MoveX / MoveY（B 写的碰撞）
//    tuning.h  —— 所有手感常数（STEP / GRAVITY / JUMP_V / DASH_* …）
// =====================================================================
#include "player.h"
#include "tuning.h"

#include <cmath>

Player::Player()
{
    body.x = 0.0f;
    body.y = 0.0f;
    body.vx = 0.0f;
    body.vy = 0.0f;
    body.w = PLAYER_W;      // 碰撞盒故意比格子窄一点：贴墙角不粘
    body.h = PLAYER_H;
    body.onGround = false;

    facing = 1;
    dashing = false;
    dashTime = 0.0f;
    dashCd = 0.0f;
    invuln = 0.0f;
    coyote = 0.0f;
    jumpBuf = 0.0f;
    jumpHeldLast = false;
}

void Player::Update(const Input& in, const TileMapView& map, float dt)
{
    // ---------------------------------------------------------------
    // ① 计时器统一递减
    //    "还剩多久"这种量永远用倒计时表示：每帧减 dt，减到 <= 0 就失效。
    //    好处是判断的时候只需要比较一个数，不用记开始时间。
    // ---------------------------------------------------------------
    if (dashCd > 0.0f)   dashCd   -= dt;
    if (invuln > 0.0f)   invuln   -= dt;
    if (dashTime > 0.0f) dashTime -= dt;

    // ---------------------------------------------------------------
    // ② 朝向
    //    朝向只由"这一帧有没有按方向键"决定，松开不改变朝向。
    //    这样站着不动的时候，角色仍然面朝上次走的方向。
    // ---------------------------------------------------------------
    if (in.left && !in.right)       facing = -1;
    else if (in.right && !in.left)  facing = 1;

    // ---------------------------------------------------------------
    // ③ 冲刺：按一下触发，持续 DASH_TIME 秒，冷却 DASH_CD 秒
    //    冲刺期间无视重力和摩擦，直接用 DASH_SPEED 推着走。
    //    DASH_IFRAME 是"冲刺无敌时间"，让玩家能穿过敌人 —— 这是手感的关键：
    //    冲刺要么用来赶路，要么用来穿身，两个动作要能同时成立。
    // ---------------------------------------------------------------
    if (in.dashPressed && dashCd <= 0.0f && !dashing)
    {
        dashing  = true;
        dashTime = DASH_TIME;
        dashCd   = DASH_CD;
        invuln   = DASH_IFRAME;
    }
    if (dashTime <= 0.0f) dashing = false;

    // ---------------------------------------------------------------
    // ④ 水平速度
    //    加速/减速都走同一条路：v += a * dt，最后夹到 MAX_VX 以内。
    //    空中控制力打折（AIR_CTRL），因为"空中和地面一样灵活"会显得飘。
    // ---------------------------------------------------------------
    if (dashing)
    {
        body.vx = facing * DASH_SPEED;      // 冲刺：速度直接给定，不用加速度
    }
    else
    {
        int dir = (in.right ? 1 : 0) - (in.left ? 1 : 0);
        if (dir != 0)
        {
            float ctrl = body.onGround ? 1.0f : AIR_CTRL;
            body.vx += dir * ACC_X * ctrl * dt;
        }
        else
        {
            // 松手：往 0 收。一次减 FRICTION*dt，减过头就归零（别来回抖）
            float f = FRICTION * dt;
            if (body.vx > f)        body.vx -= f;
            else if (body.vx < -f)  body.vx += f;
            else                    body.vx = 0.0f;
        }
        if (body.vx >  MAX_VX) body.vx =  MAX_VX;
        if (body.vx < -MAX_VX) body.vx = -MAX_VX;
    }

    // ---------------------------------------------------------------
    // ⑤ 跳跃：土狼时间 + 输入缓冲
    //    土狼时间：刚走出平台边缘的 COYOTE 秒内仍允许起跳（治"我明明按了"）
    //    输入缓冲：落地前 JUMP_BUF 秒内按的跳跃会记住（治"落地瞬间按没反应"）
    //    两个都是"容错"，容错是手感的全部秘密。
    // ---------------------------------------------------------------
    if (body.onGround) coyote = COYOTE;
    else if (coyote > 0.0f) coyote -= dt;

    if (in.jumpPressed) jumpBuf = JUMP_BUF;
    else if (jumpBuf > 0.0f) jumpBuf -= dt;

    if (jumpBuf > 0.0f && coyote > 0.0f && !dashing)
    {
        body.vy = -JUMP_V;      // 屏幕坐标 y 向下，所以"向上"是负的
        jumpBuf = 0.0f;
        coyote  = 0.0f;
    }

    // ---------------------------------------------------------------
    // ⑥ 重力 + 短跳
    //    "松手就减速上升"（CUT_VY）：跳多高由按住多久决定，
    //    这是最便宜也最好用的手感技巧，比做多段跳简单得多。
    // ---------------------------------------------------------------
    if (dashing)
    {
        body.vy = 0.0f;         // 冲刺期间走直线
    }
    else
    {
        body.vy += GRAVITY * dt;
        if (!in.jumpHeld && body.vy < CUT_VY) body.vy = CUT_VY;
        if (body.vy > MAX_FALL) body.vy = MAX_FALL;
    }
    jumpHeldLast = in.jumpHeld;

    // ---------------------------------------------------------------
    // ⑦ 位移：先横后竖，交给 physics.cpp 的分轴移动
    //    为什么分轴：撞墙时只该把 x 顶回来，撞地面时只该把 y 顶回来。
    //    一次算两个方向，就会在墙角被"挤"进去。
    // ---------------------------------------------------------------
    MoveX(map, body, body.vx * dt);
    MoveY(map, body, body.vy * dt);

    // 落地判定：脚下几厘米内有 '#' 或 '=' 就算站着
    bool ground = GroundProbe(map, body);
    body.onGround = ground;

    // 落地不该保留"往下砸"的速度，否则下一帧会穿进地板再被顶出来（抖动）
    if (ground && body.vy > 0.0f) body.vy = 0.0f;
    if (ground) coyote = COYOTE;
}
