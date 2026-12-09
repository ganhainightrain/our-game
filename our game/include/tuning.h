#ifndef TUNING_H
#define TUNING_H

const float STEP = 1.0f / 60.0f;  // 固定步长
const float MAX_VX = 12.0f;   // 水平限速
const float ACC_X = 90.0f;   // 地面加速度
const float AIR_CTRL = 0.7f;    // 空中控制系数（乘在 ACC_X 上）
const float FRICTION = 80.0f;   // 松手减速度
const float GRAVITY = 60.0f;
const float JUMP_V = 18.0f;   // 起跳初速度
const float CUT_VY = -10.0f;  // 松键截断到多少
const float MAX_FALL = 30.0f;   // 终端下落速度
const float COYOTE = 0.10f;   // 土狼时间
const float JUMP_BUF = 0.10f;   // 跳跃缓冲
const float DASH_SPEED = 30.0f;
const float DASH_TIME = 0.15f;
const float DASH_CD = 0.45f;
const float DASH_IFRAME = 0.20f;
const float PLAYER_W = 0.8f;    // 碰撞盒比贴图窄，手感更宽容
const float PLAYER_H = 1.8f;


#endif // !TUNING_H

