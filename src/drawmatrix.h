/*
 * drawmatrix.h
 *
 * Backend independent math for the draw functions in draw.h.
 *
 * The draw functions describe where a shape goes with a 4x4 column major
 * matrix (the "location matrix") that takes the shape's unit vertices (a unit
 * square from 0 to 1, or from -.5 to .5 when centered) to OpenGL's normalized
 * device coordinates (-1 to 1, y up) of the current viewport. The OpenGL
 * backend gives the matrix to its shaders; the SDL backend transforms the
 * vertices on the cpu with transformToViewport().
 */

#pragma once

#include "matgui/draw.h"
#include <cmath>

namespace matgui {

struct ViewportPoint {
    float x = 0;
    float y = 0;
};

inline void identityMatrix(float *matrix) {
    for (int i = 0; i < 16; ++i) {
        matrix[i] = 0;
    }
    for (int i = 0; i < 4; ++i) {
        matrix[i + i * 4] = 1;
    }
}

// Matrix for a unit shape that is scaled to scaleX * scaleY pixels, rotated
// by the angle a (radians) and moved to p (pixels, y down) in a viewport of
// the size width * height pixels
inline void modelMatrix(float *matrix,
                        vec p,
                        double a,
                        double scaleX,
                        double scaleY,
                        double width,
                        double height) {
    identityMatrix(matrix);

    double s = 0, c = 1;
    if (a != 0) {
        s = std::sin(a);
        c = std::cos(a);
    }

    matrix[0] = static_cast<float>(c * scaleX / width * 2);
    matrix[1] = static_cast<float>(s * scaleX / width * 2);
    matrix[4] = static_cast<float>(s * scaleY / height * 2);
    matrix[5] = static_cast<float>(-c * scaleY / height * 2);

    matrix[12] = static_cast<float>(p.x / width * 2 - 1.);
    matrix[13] = static_cast<float>(-p.y / height * 2 + 1.);
    matrix[14] = static_cast<float>(p.z);
}

// Matrix that takes the unit square's vertices (1, 0), (0, 0) and (0, 1) to
// the corners v2, v1 and v3 of a triangle
inline void triangleMatrix(
    float *matrix, vec v1, vec v2, vec v3, double width, double height) {
    using T = float;
    // clang-format off
    const T location[] = {
        static_cast<T>((v2.x - v1.x) / width * 2.),
        static_cast<T>(-(v2.y - v1.y) / height * 2.),
        static_cast<T>(v2.z - v1.z), 0,

        static_cast<T>((v3.x - v1.x) / width * 2),
        static_cast<T>(-(v3.y - v1.y) / height * 2), 0, 0,
        0, 0, 1, 0,
        static_cast<T>(v1.x / width * 2. - 1.),
        static_cast<T>(-v1.y / height * 2. + 1.), static_cast<T>(v1.z), 1,
    };
    // clang-format on
    for (int i = 0; i < 16; ++i) {
        matrix[i] = location[i];
    }
}

// Matrix that takes the unit square's vertices (1, 0) and (0, 0) to the end
// points v2 and v1 of a line
inline void lineMatrix(
    float *matrix, vec v1, vec v2, double width, double height) {
    using T = float;
    // clang-format off
    const T location[] = {
        static_cast<T>((v2.x - v1.x) / width * 2.),
        static_cast<T>(-(v2.y - v1.y) / height * 2.),
        static_cast<T>(v2.z - v1.z), 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        static_cast<T>(v1.x / width * 2. - 1.),
        static_cast<T>(-v1.y / height * 2. + 1.), static_cast<T>(v1.z), 1,
    };
    // clang-format on
    for (int i = 0; i < 16; ++i) {
        matrix[i] = location[i];
    }
}

// Transform the vertex (x, y, 0, 1) with a location matrix and return its
// position in pixels (y down) in a viewport of the size width * height
inline ViewportPoint transformToViewport(
    const float *matrix, float x, float y, float width, float height) {
    auto clipX = matrix[0] * x + matrix[4] * y + matrix[12];
    auto clipY = matrix[1] * x + matrix[5] * y + matrix[13];
    auto clipW = matrix[3] * x + matrix[7] * y + matrix[15];
    if (clipW != 0.f && clipW != 1.f) {
        clipX /= clipW;
        clipY /= clipW;
    }
    return {(clipX + 1.f) * .5f * width, (1.f - clipY) * .5f * height};
}

} // namespace matgui
