// 由王梓秋完成。
#ifndef REPLAY_SYSTEM_H
#define REPLAY_SYSTEM_H

#include <string>
#include <vector>

#include "player.h"

struct ReplayFrame {
    unsigned char mask = 0;

    static unsigned char Pack(const Input& in);
    static Input Unpack(unsigned char mask);
};

class Replay {
public:
    explicit Replay(int fps = 60) : fps_(fps) {}

    void   Clear();
    void   Record(const Input& in);
    size_t FrameCount() const { return frames_.size(); }
    float  Seconds() const;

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
