// Tests for the backend independent location matrices (src/drawmatrix.h)

#include "drawmatrix.h"
#include "mls-unit-test/unittest.h"
#include <cmath>

using namespace matgui;

namespace {

bool near(float a, float b) {
    return std::abs(a - b) < 1e-3f;
}

bool near(ViewportPoint p, float x, float y) {
    return near(p.x, x) && near(p.y, y);
}

} // namespace

TEST_SUIT_BEGIN(MatguiDrawMatrix)

TEST_CASE("identity matrix") {
    float m[16];
    identityMatrix(m);
    for (int i = 0; i < 16; ++i) {
        ASSERT_EQ(m[i], ((i % 5 == 0) ? 1.f : 0.f));
    }
}

TEST_CASE("model matrix places the unit square") {
    float m[16];
    modelMatrix(m, {10, 20}, 0, 30, 40, 200, 100);

    ASSERT_TRUE(near(transformToViewport(m, 0, 0, 200, 100), 10, 20));
    ASSERT_TRUE(near(transformToViewport(m, 1, 0, 200, 100), 40, 20));
    ASSERT_TRUE(near(transformToViewport(m, 0, 1, 200, 100), 10, 60));
    ASSERT_TRUE(near(transformToViewport(m, 1, 1, 200, 100), 40, 60));
    ASSERT_TRUE(near(transformToViewport(m, -.5, -.5, 200, 100), -5, 0));
}

TEST_CASE("model matrix rotation") {
    float m[16];
    // A quarter turn: the x axis of the shape points up on the screen (y
    // down), as the OpenGL backend has always drawn it
    modelMatrix(m, {50, 50}, std::acos(0.), 10, 20, 100, 100);

    ASSERT_TRUE(near(transformToViewport(m, 0, 0, 100, 100), 50, 50));
    ASSERT_TRUE(near(transformToViewport(m, 1, 0, 100, 100), 50, 40));
    ASSERT_TRUE(near(transformToViewport(m, 0, 1, 100, 100), 70, 50));
}

TEST_CASE("triangle matrix") {
    float m[16];
    triangleMatrix(m, {1, 2}, {30, 4}, {5, 60}, 100, 100);

    // The unit square's vertices (1, 0), (0, 0) and (0, 1) are v2, v1, v3
    ASSERT_TRUE(near(transformToViewport(m, 1, 0, 100, 100), 30, 4));
    ASSERT_TRUE(near(transformToViewport(m, 0, 0, 100, 100), 1, 2));
    ASSERT_TRUE(near(transformToViewport(m, 0, 1, 100, 100), 5, 60));
}

TEST_CASE("line matrix") {
    float m[16];
    lineMatrix(m, {7, 8}, {90, 10}, 320, 240);

    ASSERT_TRUE(near(transformToViewport(m, 1, 0, 320, 240), 90, 10));
    ASSERT_TRUE(near(transformToViewport(m, 0, 0, 320, 240), 7, 8));
}

TEST_CASE("perspective division") {
    float m[16];
    identityMatrix(m);
    m[15] = 2; // w = 2 for every vertex: everything is half as far out

    ASSERT_TRUE(near(transformToViewport(m, 1, 1, 100, 100), 75, 25));
}

TEST_SUIT_END
