/*
 * draw.cpp
 *
 * The draw functions of draw.h for the SDL backend.
 *
 * Shapes are transformed by their location matrices on the cpu (see
 * drawmatrix.h) and drawn with SDL_RenderGeometry. Lines that are one pixel
 * wide are drawn with SDL_RenderDrawLinesF, wider ones as triangles. There is
 * no depth buffer: z coordinates are ignored and shapes are drawn in order.
 */

#include "matgui/draw.h"

#include "../../drawmatrix.h"
#include "matgui/matgui-constants.h"
#include "matgui/paint.h"
#include "sdlgeometry.h"
#include "sdlrender.h"
#include <cmath>
#include <vector>

namespace matgui {

namespace {

SDL_Renderer *renderer = nullptr; // See sdlbackend::currentRenderer()

struct ViewportData {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

std::vector<ViewportData> viewportStack = {{0, 0, 0, 0}};

// The unit shapes, the same as the OpenGL backend's vertex buffers
const float squareVertices[8] = {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 1.f, 1.f};
const float centeredVertices[8] = {.5f, -.5f, -.5f, -.5f, -.5f, .5f, .5f, .5f};

const std::vector<float> &ellipseVertices() {
    static const auto ellipse = [] {
        const size_t count = 20;
        auto vertices = std::vector<float>(count * 2);
        for (size_t i = 0; i < count; ++i) {
            auto a = static_cast<double>(i) / count * pi2;
            vertices.at(i * 2) = static_cast<float>(.5 + std::sin(a) / 2);
            vertices.at(i * 2 + 1) = static_cast<float>(.5 + std::cos(a) / 2);
        }
        return vertices;
    }();
    return ellipse;
}

// Buffers that are reused between the calls
std::vector<SDL_FPoint> points;
std::vector<SDL_Vertex> vertices;
std::vector<int> indices;

float screenWidth() {
    return static_cast<float>(viewportStack.back().width);
}

float screenHeight() {
    return static_cast<float>(viewportStack.back().height);
}

void applyViewport() {
    if (!renderer) {
        return;
    }
    auto &v = viewportStack.back();
    auto rect = SDL_Rect{v.x, v.y, v.width, v.height};
    SDL_RenderSetViewport(renderer, &rect);
}

// Transform count unit vertices to pixels in the current viewport
void transform(const float *matrix, const float *unitVertices, int count) {
    points.clear();
    for (int i = 0; i < count; ++i) {
        auto p = transformToViewport(matrix,
                                     unitVertices[i * 2],
                                     unitVertices[i * 2 + 1],
                                     screenWidth(),
                                     screenHeight());
        points.push_back({p.x, p.y});
    }
}

SDL_Color sdlColor(const ColorStyle &style) {
    return sdlgeometry::toSdlColor(style.r, style.g, style.b, style.a);
}

// Fill the convex polygon in points, with texture coordinates if textured
void fill(SDL_Color color,
          SDL_Texture *texture = nullptr,
          const float *texCoords = nullptr) {
    vertices.clear();
    indices.clear();
    for (size_t i = 0; i < points.size(); ++i) {
        auto texCoord = SDL_FPoint{0, 0};
        if (texCoords) {
            texCoord = {texCoords[i * 2], texCoords[i * 2 + 1]};
        }
        vertices.push_back(sdlgeometry::vertex(points.at(i), color, texCoord));
    }
    sdlgeometry::appendFanIndices(0, static_cast<int>(points.size()), indices);

    SDL_RenderGeometry(renderer,
                       texture,
                       vertices.data(),
                       static_cast<int>(vertices.size()),
                       indices.data(),
                       static_cast<int>(indices.size()));
}

// Draw lines between the points in points, and back to the first if closed
void stroke(const LineStyle &line, bool closed) {
    if (points.size() < 2) {
        return;
    }
    auto color = sdlColor(line);
    auto width = line.width();

    if (width <= 1.f) {
        if (closed) {
            points.push_back(points.front());
        }
        SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
        SDL_RenderDrawLinesF(
            renderer, points.data(), static_cast<int>(points.size()));
        return;
    }

    vertices.clear();
    indices.clear();
    auto count = closed ? points.size() : points.size() - 1;
    for (size_t i = 0; i < count; ++i) {
        sdlgeometry::appendThickLine(points.at(i),
                                     points.at((i + 1) % points.size()),
                                     width,
                                     color,
                                     vertices,
                                     indices);
    }
    SDL_RenderGeometry(renderer,
                       nullptr,
                       vertices.data(),
                       static_cast<int>(vertices.size()),
                       indices.data(),
                       static_cast<int>(indices.size()));
}

// Fill and outline the unit shape transformed by location
void drawShape(const float *location,
               const float *unitVertices,
               int count,
               const Paint *paint) {
    if (!renderer) {
        return;
    }
    if (paint->fill) {
        transform(location, unitVertices, count);
        fill(sdlColor(paint->fill));
    }
    if (paint->line) {
        transform(location, unitVertices, count);
        stroke(paint->line, true);
    }
}

} // namespace

namespace sdlbackend {

SDL_Renderer *currentRenderer() {
    return renderer;
}

void currentRenderer(SDL_Renderer *value) {
    renderer = value;
    applyViewport();
}

} // namespace sdlbackend

void drawRect(
    double x, double y, double width, double height, const class Paint *paint) {
    float location[16];
    modelMatrix(
        location, {x, y}, 0, width, height, screenWidth(), screenHeight());
    drawRect(location, paint);
}

void drawRect(const float *location, const class Paint *paint) {
    drawShape(location, squareVertices, 4, paint);
}

void drawTriangle(vec v1, vec v2, vec v3, const Paint *paint) {
    float location[16];
    triangleMatrix(location, v1, v2, v3, screenWidth(), screenHeight());
    drawTriangle(location, paint);
}

void drawTriangle(const float *location, const class Paint *paint) {
    drawShape(location, squareVertices, 3, paint);
}

void drawEllipse(
    double x, double y, double width, double height, const class Paint *paint) {
    float location[16];
    modelMatrix(
        location, {x, y}, 0, width, height, screenWidth(), screenHeight());
    drawEllipse(location, paint);
}

void drawEllipse(const float *location, const class Paint *paint) {
    auto &ellipse = ellipseVertices();
    drawShape(
        location, ellipse.data(), static_cast<int>(ellipse.size() / 2), paint);
}

void drawTextureRect(const float *locationMatrix,
                     int textureId,
                     DrawStyle_t style) {
    if (!renderer) {
        return;
    }
    auto texture =
        sdlbackend::sdlTexture(static_cast<unsigned>(textureId), renderer);
    if (!texture) {
        return;
    }
    auto unitVertices =
        (style & DrawStyle::CenterOrigo) ? centeredVertices : squareVertices;
    transform(locationMatrix, unitVertices, 4);
    fill({255, 255, 255, 255}, texture, squareVertices);
}

void drawTextureRect(
    vec p, double a, double sx, double sy, int textureId, DrawStyle_t style) {
    float location[16];
    modelMatrix(location, p, a, sx, sy, screenWidth(), screenHeight());
    drawTextureRect(location, textureId, style);
}

void drawLine(
    double x1, double y1, double x2, double y2, const class Paint *paint) {
    drawLine(vec{x1, y1}, vec{x2, y2}, paint);
}

void drawLine(vec v1, vec v2, const class Paint *paint) {
    if (!renderer || !paint->line) {
        return;
    }
    float location[16];
    lineMatrix(location, v1, v2, screenWidth(), screenHeight());
    transform(location, squareVertices, 2);
    stroke(paint->line, false);
}

void setDimensions(int width, int height) {
    viewportStack.front() = {0, 0, width, height};
    applyViewport();
}

void pushViewport(int x, int y, int width, int height) {
    viewportStack.push_back({x, y, width, height});
    applyViewport();
}

void popViewport() {
    if (viewportStack.size() > 1) {
        viewportStack.pop_back();
    }
    applyViewport();
}

bool initDrawModule(double width, double height) {
    setDimensions(static_cast<int>(width), static_cast<int>(height));
    return true;
}

void setDepthEnabled(bool) {
    // SDL_Renderer has no depth buffer
}

void QuitDrawModule() {
}

void clear(float r, float g, float b, float a, bool) {
    if (!renderer) {
        return;
    }
    auto color = sdlgeometry::toSdlColor(r, g, b, a);
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderClear(renderer);
}

} // namespace matgui
