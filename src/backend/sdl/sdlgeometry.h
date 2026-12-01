/*
 * sdlgeometry.h
 *
 * Helpers that turn matgui's shapes into SDL_RenderGeometry triangles (SDL
 * backend). Free of renderer state, so that they can be tested.
 */

#pragma once

#include <SDL2/SDL_render.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace matgui {

namespace sdlgeometry {

inline Uint8 colorComponent(float value) {
    return static_cast<Uint8>(std::lround(std::clamp(value, 0.f, 1.f) * 255.f));
}

inline SDL_Color toSdlColor(float r, float g, float b, float a) {
    return {colorComponent(r),
            colorComponent(g),
            colorComponent(b),
            colorComponent(a)};
}

inline SDL_Vertex vertex(SDL_FPoint position,
                         SDL_Color color,
                         SDL_FPoint texCoord = {0, 0}) {
    auto v = SDL_Vertex{};
    v.position = position;
    v.color = color;
    v.tex_coord = texCoord;
    return v;
}

// Triangles for a convex polygon with count vertices starting at first: a
// fan from the first vertex, like GL_TRIANGLE_FAN
inline void appendFanIndices(int first, int count, std::vector<int> &indices) {
    for (int i = 1; i + 1 < count; ++i) {
        indices.push_back(first);
        indices.push_back(first + i);
        indices.push_back(first + i + 1);
    }
}

// A line from a to b that is width pixels wide, as two triangles
inline void appendThickLine(SDL_FPoint a,
                            SDL_FPoint b,
                            float width,
                            SDL_Color color,
                            std::vector<SDL_Vertex> &vertices,
                            std::vector<int> &indices) {
    auto dx = b.x - a.x;
    auto dy = b.y - a.y;
    auto length = std::sqrt(dx * dx + dy * dy);
    if (length <= 0.f) {
        return;
    }
    // Half the width, perpendicular to the line
    auto nx = -dy / length * width / 2.f;
    auto ny = dx / length * width / 2.f;

    auto first = static_cast<int>(vertices.size());
    vertices.push_back(vertex({a.x + nx, a.y + ny}, color));
    vertices.push_back(vertex({b.x + nx, b.y + ny}, color));
    vertices.push_back(vertex({b.x - nx, b.y - ny}, color));
    vertices.push_back(vertex({a.x - nx, a.y - ny}, color));
    appendFanIndices(first, 4, indices);
}

} // namespace sdlgeometry

} // namespace matgui
