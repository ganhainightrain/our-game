#ifndef GAME_PLAYER_H
#define GAME_PLAYER_H
#include"physics.h"
struct Input {
    bool left, right;
    bool jumpHeld;       // 按住
    bool jumpPressed;    // 这一帧刚按下
    bool dashPressed;    // 这一帧刚按下
    bool attackPressed;  // 留给 combat
};
//123
struct Player {
    Body  body;
    int   facing;        // +1 右 / -1 左
    bool  dashing;
    float dashTime, dashCd, invuln, coyote, jumpBuf;
    bool  jumpHeldLast;  // 上一帧是否按住

    Player();
    void Update(const Input&, const TileMapView&, float dt);
    bool Dashing() const { return dashing; }
    bool Invulnerable() const { return invuln > 0.0f; }
};

#endif
