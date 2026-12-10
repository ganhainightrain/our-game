#pragma once
// Preserve the original aggregate order: x,y,vx,vy,w,h,onGround.
struct Body {
    float x = 0, y = 0, vx = 0, vy = 0, w = 0.8f, h = 1.8f;
    bool onGround = false;
};
// Non-owning view: every row must contain at least w characters.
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
// Call X before Y. Swept scans prevent high-speed tunnelling.
void MoveX(const TileMapView&, Body&, float dx, bool phaseCurtain = false);
void MoveY(const TileMapView&, Body&, float dy, bool oneWayAllowed = true);
bool AabbOverlap(float ax, float ay, float aw, float ah,
                 float bx, float by, float bw, float bh);
