// 由蒋铭臻完成。
#pragma once
struct Body {
    float x = 0, y = 0, vx = 0, vy = 0, w = 0.8f, h = 1.8f;
    bool onGround = false;
};
struct TileMapView {
    int w, h;
    const char* const* rows;
    char at(int x, int y) const {
        if (!rows || x < 0 || x >= w || y < 0 || y >= h || !rows[y]) return '#';
        return rows[y][x];
    }
};
constexpr bool SolidTile(char tile) {
    return tile == '#' || tile == '~' || tile == 'X' || tile == 'G';
}
bool OverlapSolid(const TileMapView&, float x, float y, float w, float h);
bool GroundProbe(const TileMapView&, const Body&);
void MoveX(const TileMapView&, Body&, float dx, bool phaseCurtain = false);
void MoveY(const TileMapView&, Body&, float dy, bool oneWayAllowed = true);
bool AabbOverlap(float ax, float ay, float aw, float ah,
                 float bx, float by, float bw, float bh);
