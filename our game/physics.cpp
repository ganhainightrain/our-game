#include<iostream>
#include<cmath>
#include "physics.h"
using namespace std;
//123
static const float SKIN = 0.001f;

bool OverlapSolid(const TileMapView& m, float x, float y, float w, float h) {
    if (w <= 0 || h <= 0) return false;
    int x0 = (int)floor(x + SKIN), x1 = (int)floor(x + w - SKIN);
    int y0 = (int)floor(y + SKIN), y1 = (int)floor(y + h - SKIN);
    for (int ty = y0; ty <= y1; ++ty)
        for (int tx = x0; tx <= x1; ++tx)
            if (m.at(tx, ty) == '#') return true;
    return false;
}

bool GroundProbe(const TileMapView& m, const Body& b) {
    int x0 = (int)floor(b.x + SKIN), x1 = (int)floor(b.x + b.w - SKIN);
    int ty = (int)floor(b.y + b.h + 0.06f);
    for (int tx = x0; tx <= x1; ++tx) {
        char c = m.at(tx, ty);
        if (c == '#' || c == '=') return true;
    }
    return false;
}


void MoveX(const TileMapView& m, Body& b, float dx) {
    if (dx == 0) return;
    b.x += dx;
    if (!OverlapSolid(m, b.x, b.y, b.w, b.h)) return;

    int x0 = (int)floor(b.x + SKIN), x1 = (int)floor(b.x + b.w - SKIN);
    int y0 = (int)floor(b.y + SKIN), y1 = (int)floor(b.y + b.h - SKIN);

    if (dx > 0) {
        float limit = 1e9f;
        for (int ty = y0; ty <= y1; ++ty)
            for (int tx = x0; tx <= x1; ++tx)
                if (m.at(tx, ty) == '#') {
                    float l = (float)tx - b.w - SKIN;
                    if (l < limit) limit = l;
                }
        if (limit < 1e8f) b.x = limit;
    }
    else {
        float limit = -1e9f;
        for (int ty = y0; ty <= y1; ++ty)
            for (int tx = x0; tx <= x1; ++tx)
                if (m.at(tx, ty) == '#') {
                    float l = (float)(tx + 1) + SKIN;
                    if (l > limit) limit = l;
                }
        if (limit > -1e8f) b.x = limit;
    }
    b.vx = 0;
}



void MoveY(const TileMapView& m, Body& b, float dy) {
    if (dy == 0) return;
    float prevBottom = b.y + b.h;
    b.y += dy;

    int x0 = (int)floor(b.x + SKIN), x1 = (int)floor(b.x + b.w - SKIN);
    int y0 = (int)floor(b.y + SKIN), y1 = (int)floor(b.y + b.h - SKIN);

    bool hit = false;
    float limit = (dy > 0) ? 1e9f : -1e9f;

    for (int ty = y0; ty <= y1; ++ty)
        for (int tx = x0; tx <= x1; ++tx) {
            char c = m.at(tx, ty);
            bool block = false;
            if (c == '#') block = true;
            else if (c == '=' && dy > 0 && prevBottom <= (float)ty + SKIN) block = true;  // 单向：只从上方
            if (!block) continue;
            hit = true;
            if (dy > 0) {
                float l = (float)ty - b.h - SKIN;
                if (l < limit) limit = l;
            }
            else {
                float l = (float)(ty + 1) + SKIN;
                if (l > limit) limit = l;
            }
        }

    if (hit) {
        b.y = limit;
        b.vy = 0;
        if (dy > 0) b.onGround = true;
    }
}

bool AabbOverlap(float ax, float ay, float aw, float ah,
    float bx, float by, float bw, float bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}