// 由王梓秋在ai辅助下完成。
#include "test.h"
void PhysicsTests() {
    TestMap data;
    for (int y = 1; y < 19; ++y) data.cells[y][10] = '#';
    for (int x = 2; x < 9; ++x) data.cells[10][x] = '=';
    auto m = data.View();
    Body b{3, 14, 12, 0, .8f, 1.8f, false};
    MoveX(m, b, 15); CHECK(Near(b.x, 9.2f)); CHECK(b.vx == 0);
    b.x = 15; b.vx = -30; MoveX(m, b, -12); CHECK(Near(b.x, 11));
    b = Body{3, 2, 0, 0, .8f, 1.8f, false};
    for (int i = 0; i < 120; ++i) { b.vy = std::min(MAX_FALL, b.vy + GRAVITY * STEP); MoveY(m, b, b.vy * STEP); }
    CHECK(Near(b.y + b.h, 10)); CHECK(GroundProbe(m, b));
    b = Body{3, 11, 0, -18, .8f, 1.8f, false};
    MoveY(m, b, -4); CHECK(Near(b.y, 7)); CHECK(!GroundProbe(m, b));
    b = Body{3, 9.5f, 0, 0, .8f, 1, false};
    CHECK(!GroundProbe(m, b));
    b = Body{3, 5, 0, 40, .8f, 1.8f, false};
    MoveY(m, b, 10); CHECK(Near(b.y + b.h, 10));
    b = Body{3, 5, 0, 40, .8f, 1.8f, false};
    MoveY(m, b, 30, false); CHECK(Near(b.y + b.h, 19));
    b = Body{3, 3, 0, -30, .8f, 1.8f, false};
    MoveY(m, b, -10); CHECK(Near(b.y, 1)); CHECK(b.vy == 0);
    b = Body{3, 12, 0, 0, .8f, 1.8f, false};
    MoveX(m, b, -100); CHECK(Near(b.x, 1));
    b.x = 20; MoveX(m, b, 100); CHECK(Near(b.x + b.w, 39));
    b = Body{8.8f, 17, 30, 30, .8f, 1.8f, false};
    for (int i = 0; i < 120; ++i) { MoveX(m, b, .5f); MoveY(m, b, .5f); }
    CHECK(!OverlapSolid(m, b.x, b.y, b.w, b.h)); CHECK(GroundProbe(m, b));
    CHECK(!AabbOverlap(0,0,1,1,1,0,1,1));
    CHECK(AabbOverlap(0,0,1,1,.9f,0,1,1));
    CHECK(m.at(-1, 0) == '#');
    b = Body{3.5f, 8.2f, 0, 0, 1, 1.8f, true};
    for (int i = 0; i < 300; ++i) MoveY(m, b, GRAVITY * STEP * STEP);
    CHECK(Near(b.y, 8.2f));
}
