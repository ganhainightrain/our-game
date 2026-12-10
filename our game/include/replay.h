// =====================================================================
//  replay.h —— 输入录制与回放（D 部分 · 模块二）
//
//  它解决的问题：手感调不出来、bug 复现不了。
//  录：把每帧的 Input 压成一个字节存下来；放：原样吐回去喂给 Player::Update。
//  于是"我刚刚那个跳"可以重放一百遍，不用人手重复按。
//
//  对接关系：
//    · B 的 player.h —— Input 结构（left/right/jumpHeld/jumpPressed/dashPressed/attackPressed）
//    · 主循环        —— 每帧 replay.Record(in)，回放时 in = replay.At(i)
// =====================================================================
#ifndef REPLAY_SYSTEM_H
#define REPLAY_SYSTEM_H

#include <string>
#include <vector>

#include "player.h"     // 只用到 Input，不依赖 Player 的实现

// 一帧 = 一个字节（6 个 bit），比存一整个 struct 省 5/6 的空间
struct ReplayFrame {
    unsigned char mask = 0;

    static unsigned char Pack(const Input& in);   // Input  → 1 字节
    static Input Unpack(unsigned char mask);      // 1 字节 → Input
};

class Replay {
public:
    explicit Replay(int fps = 60) : fps_(fps) {}

    void   Clear();                          // 清空录制
    void   Record(const Input& in);          // 每帧调一次
    size_t FrameCount() const { return frames_.size(); }
    float  Seconds() const;                  // 时长，答辩时显示"这段 12.5 秒"

    Input  At(size_t frame) const;           // 回放：第 frame 帧的输入（越界返回空输入）
    unsigned char MaskAt(size_t frame) const;

    // 文本格式存盘 / 读回：能进 git，能 diff，人也能看懂
    //   # replay v1
    //   120 0        ← 连续 120 帧没有任何按键
    //   3 4          ← 连续 3 帧按住跳跃
    bool Save(const std::string& path, std::string& err) const;
    bool Load(const std::string& path, std::string& err);

    static const int MAX_FRAMES = 60 * 60 * 20;   // 20 分钟上限，防止读坏文件把内存撑爆

private:
    int fps_ = 60;
    std::vector<unsigned char> frames_;
};

#endif // REPLAY_SYSTEM_H
