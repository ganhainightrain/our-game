// 由王梓秋完成。
#include "replay.h"

#include <fstream>
#include <sstream>

using namespace std;

unsigned char ReplayFrame::Pack(const Input& in)
{
    unsigned char m = 0;
    if (in.left)          m |= 1;
    if (in.right)         m |= 2;
    if (in.jumpHeld)      m |= 4;
    if (in.jumpPressed)   m |= 8;
    if (in.dashPressed)   m |= 16;
    if (in.attackPressed) m |= 32;
    return m;
}

Input ReplayFrame::Unpack(unsigned char mask)
{
    Input in{};
    in.left          = (mask & 1) != 0;
    in.right         = (mask & 2) != 0;
    in.jumpHeld      = (mask & 4) != 0;
    in.jumpPressed   = (mask & 8) != 0;
    in.dashPressed   = (mask & 16) != 0;
    in.attackPressed = (mask & 32) != 0;
    return in;
}

void Replay::Clear()
{
    frames_.clear();
}

void Replay::Record(const Input& in)
{
    if ((int)frames_.size() >= MAX_FRAMES) return;
    frames_.push_back(ReplayFrame::Pack(in));
}

float Replay::Seconds() const
{
    if (fps_ <= 0) return 0.0f;
    return (float)frames_.size() / (float)fps_;
}

Input Replay::At(size_t frame) const
{
    if (frame >= frames_.size()) return Input{};
    return ReplayFrame::Unpack(frames_[frame]);
}

unsigned char Replay::MaskAt(size_t frame) const
{
    if (frame >= frames_.size()) return 0;
    return frames_[frame];
}

bool Replay::Save(const string& path, string& err) const
{
    ofstream f(path, ios::binary);
    if (!f)
    {
        err = "写不了回放文件：" + path;
        return false;
    }

    f << "# replay v1\n";
    f << "# fps " << fps_ << "  frames " << frames_.size() << "\n";
    f << "# 每行：重复次数 掩码(0~63)\n";

    size_t i = 0;
    while (i < frames_.size())
    {
        unsigned char m = frames_[i];
        size_t run = 1;
        while (i + run < frames_.size() && frames_[i + run] == m) ++run;

        f << run << " " << (int)m << "\n";
        i += run;
    }

    if (!f)
    {
        err = "写到一半失败了：" + path;
        return false;
    }
    return true;
}

bool Replay::Load(const string& path, string& err)
{
    ifstream f(path, ios::binary);
    if (!f)
    {
        err = "打不开回放文件：" + path;
        return false;
    }

    vector<unsigned char> loaded;
    string line;
    int lineNo = 0;

    while (getline(f, line))
    {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();

        if (line.empty() || line[0] == '#') continue;

        istringstream ss(line);
        long run = 0, mask = 0;
        if (!(ss >> run >> mask))
        {
            err = "第 " + to_string(lineNo) + " 行格式不对：应该写「次数 掩码」，实际是「" + line + "」";
            return false;
        }
        if (run <= 0 || run > 100000)
        {
            err = "第 " + to_string(lineNo) + " 行次数不合理：" + to_string(run);
            return false;
        }
        if (mask < 0 || mask > 63)
        {
            err = "第 " + to_string(lineNo) + " 行掩码超范围（0~63）：" + to_string(mask);
            return false;
        }
        if ((int)(loaded.size() + run) > MAX_FRAMES)
        {
            err = "回放太长，超过上限 " + to_string(MAX_FRAMES) + " 帧";
            return false;
        }
        loaded.insert(loaded.end(), (size_t)run, (unsigned char)mask);
    }

    frames_ = loaded;
    return true;
}
