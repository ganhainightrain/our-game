#ifndef PHYSICS_H
#define PHYSICS_H

struct Body {
    float x, y;       // 左上角，单位：格
    float vx, vy;     // 格/秒
    float w, h;
    bool  onGround;   // 每帧由 GroundProbe 重算，别在别处乱置
};

struct TileMapView {
    int w, h;
    const char* const* rows;          // rows[y][x]
    char at(int tx, int ty) const {   // 越界一律当墙
        if (!rows) return '#';
        if (tx < 0 || tx >= w || ty < 0 || ty >= h) return '#';
        return rows[ty][tx];
    }
};

bool OverlapSolid(const TileMapView&, float x, float y, float w, float h);
bool GroundProbe(const TileMapView&, const Body&);
void MoveX(const TileMapView&, Body&, float dx);
void MoveY(const TileMapView&, Body&, float dy);
bool AabbOverlap(float ax, float ay, float aw, float ah,
    float bx, float by, float bw, float bh);
#endif // !PHYSICS_H
