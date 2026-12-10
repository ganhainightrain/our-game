#pragma once
constexpr float STEP = 1.0f / 60.0f;
constexpr float MAX_VX = 12, ACC_X = 112, AIR_CTRL = 0.82f, FRICTION = 106;
constexpr float TURN_ACCEL = 170, AIR_FRICTION = 30;
constexpr float GRAVITY = 60, JUMP_V = 18, CUT_VY = -10, MAX_FALL = 40;
constexpr float COYOTE = 0.10f, JUMP_BUF = 0.10f;
constexpr float DASH_SPEED = 30, DASH_TIME = 0.15f, DASH_CD = 0.45f;
constexpr float DASH_IFRAME = DASH_TIME;
constexpr float PLAYER_W = 0.8f, PLAYER_H = 1.8f;
constexpr float ATK_WINDUP = 0.05f, ATK_ACTIVE = 0.10f, ATK_RECOV = 0.10f;
constexpr float ATK_TOTAL = ATK_WINDUP + ATK_ACTIVE + ATK_RECOV;
constexpr float ATK_REACH = 1.15f, INVULN = 1, HURT_TIME = 0.15f;
constexpr float AIR_JUMP_V = 15, ACTION_BUFFER = 0.12f, COMBO_BUFFER_START = 0.09f;
constexpr float BOLT_CD = 0.24f, BOLT_SPEED = 27, BOLT_RANGE = 14;
constexpr float PULSE_CD = 3.0f, PULSE_RADIUS = 3.5f, PULSE_TIME = 0.24f;
constexpr float HITSTOP = 0.05f, ENEMY_STUN = 0.20f;
constexpr int PLAYER_HP = 5, PLAYER_ATK = 3, PLAYER_DEF = 1;
constexpr int WALKER_HP = 6, FLYER_HP = 4, SHOOTER_HP = 6;
constexpr int ENEMY_ATK = 1, ENEMY_DEF = 0;
constexpr int BOSS_HP = 60, BOSS_ATK = 2, BOSS_DEF = 1; // A's Boss contract.
constexpr float WALK_SPEED = 2, FLY_SPEED = 2.5f;
constexpr float FLY_PERIOD = 2, FLY_AMPLITUDE = 1.5f;
constexpr float SHOT_INTERVAL = 1.5f, BULLET_SPEED = 6, BULLET_RANGE = 8;
constexpr int MAX_BULLETS = 8, MAX_ENEMIES = 24;
