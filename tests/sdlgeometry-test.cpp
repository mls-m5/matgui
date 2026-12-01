// Tests for the SDL backend's geometry helpers (src/backend/sdl)

#include "mls-unit-test/unittest.h"
#include "sdlgeometry.h"
#include <cmath>

using namespace matgui::sdlgeometry;

TEST_SUIT_BEGIN(MatguiSdlGeometry)

TEST_CASE("color conversion") {
    auto color = toSdlColor(0, .5f, 1, 2);
    ASSERT_EQ(color.r, 0);
    ASSERT_EQ(color.g, 128);
    ASSERT_EQ(color.b, 255);
    ASSERT_EQ(color.a, 255); // clamped
    ASSERT_EQ(toSdlColor(-1, 0, 0, 0).r, 0);
}

TEST_CASE("fan indices") {
    auto indices = std::vector<int>{};
    appendFanIndices(2, 4, indices);
    ASSERT_EQ(indices.size(), 6);
    auto expected = std::vector<int>{2, 3, 4, 2, 4, 5};
    ASSERT_TRUE(indices == expected);

    indices.clear();
    appendFanIndices(0, 2, indices); // Not a polygon
    ASSERT_EQ(indices.size(), 0);
}

TEST_CASE("thick line") {
    auto vertices = std::vector<SDL_Vertex>{};
    auto indices = std::vector<int>{};
    appendThickLine({10, 10}, {20, 10}, 4, {1, 2, 3, 4}, vertices, indices);

    ASSERT_EQ(vertices.size(), 4);
    ASSERT_EQ(indices.size(), 6);
    // Two pixels on each side of the horizontal line
    ASSERT_EQ(vertices.at(0).position.y, 12.f);
    ASSERT_EQ(vertices.at(2).position.y, 8.f);
    ASSERT_EQ(vertices.at(1).position.x, 20.f);
    ASSERT_EQ(vertices.at(3).color.a, 4);

    // A line without length is not drawn
    appendThickLine({1, 1}, {1, 1}, 4, {}, vertices, indices);
    ASSERT_EQ(vertices.size(), 4);
}

TEST_SUIT_END
