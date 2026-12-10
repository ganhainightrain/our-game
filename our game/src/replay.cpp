// =====================================================================
//  replay.cpp —— 录制回放的实现（D 部分 · 模块二）
//  核心技术只有两个：位打包（bit 操作） + 行程编码（RLE）
// =====================================================================
#include "replay.h"

#include <fstream>
#include <sstream>

using namespace std;

// =====================================================================
//  1. 位打包：6 个 bool → 1 个字节
//     bit0 左  bit1 右  bit2 按住跳  bit3 这帧按跳  bit4 冲刺  bit5 攻击
// =====================================================================
unsigned char ReplayFrame::Pack(const Input& in)
{
    unsigned char m = 0;
    if (in.left)          m |= 1;    // 0000 0001
    if (in.right)         m |= 2;    // 0000 0010
    if (in.jumpHeld)      m |= 4;    // 0000 0100
    if (in.jumpPressed)   m |= 8;    // 0000 1000
    if (in.dashPressed)   m |= 16;   // 0001 0000
    if (in.attackPressed) m |= 32;   // 0010 0000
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

// =====================================================================
//  2. 录制
// =====================================================================
void Replay::Clear()
{
    frames_.clear();
}

void Replay::Record(const Input& in)
{
    if ((int)frames_.size() >= MAX_FRAMES) return;   // 到上限就静默停止，不加长
    frames_.push_back(ReplayFrame::Pack(in));
}

float Replay::Seconds() const
{
    if (fps_ <= 0) return 0.0f;
    return (float)frames_.size() / (float)fps_;
}

Input Replay::At(size_t frame) const
{
    if (frame >= frames_.size()) return Input{};      // 越界 = 没输入，安全
    return ReplayFrame::Unpack(frames_[frame]);
}

unsigned char Replay::MaskAt(size_t frame) const
{
    if (frame >= frames_.size()) return 0;
    return frames_[frame];
}

// =====================================================================
//  3. 存盘：行程编码（RLE）
//     手感数据里"同一方向按住 0.3 秒"= 18 帧完全相同，
//     不压缩是 18 行，压缩后是「18 2」一行。
// =====================================================================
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
        while (i + run < frames_.size() && frames_[i + run] == m) ++run;   // 数相同的有几帧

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

// =====================================================================
//  4. 读盘
//     容错原则：坏行只报错不崩溃；坏文件直接整体拒绝（不许半截数据进游戏）
// =====================================================================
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
        if (!line.empty() && line.back() == '\r') line.pop_back();   // CRLF

        if (line.empty() || line[0] == '#') continue;                // 注释 / 空行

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
        loaded.insert(loaded.end(), (size_t)run, (unsigned char)mask);   // vector 批量填充
    }

    frames_ = loaded;
    return true;
}
