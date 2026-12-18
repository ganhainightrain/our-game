// 由王梓秋完成。
#ifndef REPLAY_SYSTEM_H
#define REPLAY_SYSTEM_H

#include <string>
#include <vector>

#include "player.h"

struct ReplayFrame {
    unsigned char mask = 0;

    static unsigned char Pack(const Input& in);//把一帧玩家输入中的六个布尔变量压缩成一个 8 位无符号整数
    static Input Unpack(unsigned char mask);//把 Pack 生成的一个字节还原成 Input
};

class Replay {
public:
    explicit Replay(int fps = 60) : fps_(fps) {}//构造函数

    void   Clear();//清空
    void   Record(const Input& in);//录制一帧输入，把打包后的一个字节追加到回放末尾
    size_t FrameCount() const { return frames_.size(); }//返回已经录好的帧数
    float  Seconds() const;//计算回放时长

    Input  At(size_t frame) const;
    unsigned char MaskAt(size_t frame) const;

    bool Save(const std::string& path, std::string& err) const;
    bool Load(const std::string& path, std::string& err);

    static const int MAX_FRAMES = 60 * 60 * 20;

private:
    int fps_ = 60;
    std::vector<unsigned char> frames_;
};

#endif
