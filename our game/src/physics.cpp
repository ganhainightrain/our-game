#include "physics.h"
#include <cmath>
namespace {
constexpr float SKIN = 0.001f;
int Cell(float x) { return static_cast<int>(std::floor(x)); }
}
bool OverlapSolid(const TileMapView& m, float x, float y, float w, float h) {
    if (w <= 0 || h <= 0) return false;
    for (int ty = Cell(y + SKIN); ty <= Cell(y + h - SKIN); ++ty)
        for (int tx = Cell(x + SKIN); tx <= Cell(x + w - SKIN); ++tx)
            if (SolidTile(m.at(tx, ty))) return true;
    return false;
}
bool GroundProbe(const TileMapView& m, const Body& b) {
    if (b.vy < 0 || b.w <= 0 || b.h <= 0) return false;
    const float bottom = b.y + b.h;
    const int row = Cell(bottom + 0.05f);
    if (bottom > row + SKIN) return false; // No grounding inside one-way tiles.
    for (int x = Cell(b.x + SKIN); x <= Cell(b.x + b.w - SKIN); ++x)
        if (SolidTile(m.at(x, row)) || m.at(x, row) == '=') return true;
    return false;
}
void MoveX(const TileMapView& m, Body& b, float dx, bool phaseCurtain) {
    if (!std::isfinite(dx) || dx == 0) return;
    const float target = b.x + dx;
    const int top = Cell(b.y + SKIN), bottom = Cell(b.y + b.h - SKIN);
    const auto blocked = [&](int x, int y) {
        const char tile = m.at(x, y);
        return SolidTile(tile) && !(phaseCurtain && tile == '~');
    };
    if (dx > 0) {
        for (int x = Cell(b.x + b.w - SKIN); x <= Cell(target + b.w - SKIN); ++x)
            for (int y = top; y <= bottom; ++y)
                if (blocked(x, y)) { b.x = x - b.w; b.vx = 0; return; }
    } else {
        for (int x = Cell(b.x + SKIN); x >= Cell(target + SKIN); --x)
            for (int y = top; y <= bottom; ++y)
                if (blocked(x, y)) { b.x = static_cast<float>(x + 1); b.vx = 0; return; }
    }
    b.x = target;
}
void MoveY(const TileMapView& m, Body& b, float dy, bool oneWayAllowed) {
    if (!std::isfinite(dy) || dy == 0) return;
    const float target = b.y + dy, prevBottom = b.y + b.h;
    const int left = Cell(b.x + SKIN), right = Cell(b.x + b.w - SKIN);
    b.onGround = false;
    if (dy > 0) {
        for (int y = Cell(prevBottom - SKIN); y <= Cell(target + b.h - SKIN); ++y)
            for (int x = left; x <= right; ++x) {
                const char c = m.at(x, y);
                if (SolidTile(c) || (oneWayAllowed && c == '=' && prevBottom <= y + SKIN)) {
                    b.y = y - b.h; b.vy = 0; b.onGround = true; return;
                }
            }
    } else {
        for (int y = Cell(b.y + SKIN); y >= Cell(target + SKIN); --y)
            for (int x = left; x <= right; ++x)
                if (SolidTile(m.at(x, y))) { b.y = static_cast<float>(y + 1); b.vy = 0; return; }
    }
    b.y = target;
}
bool AabbOverlap(float ax, float ay, float aw, float ah,
                 float bx, float by, float bw, float bh) {
    return aw > 0 && ah > 0 && bw > 0 && bh > 0 &&
           ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}
