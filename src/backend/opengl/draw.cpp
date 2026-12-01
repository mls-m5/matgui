/*
 * draw.cpp
 *
 *  Created on: 19 aug 2014
 *      Author: mattias
 */

#include "matgui/draw.h"

#include "matgui/paint.h"
#include <cmath>
#include <memory>
#include <vector>

#include "../../drawmatrix.h"
#include "drawcontext.h"
#include "matgui/shaderprogram.h"
#include <list>

#define debug_check_true(cond, text)                                           \
    if (not(cond))                                                             \
        debug_print("%s: %s", #cond, text);

#include "shaders/plainshader.h"
#include "shaders/textureshader.h"

namespace matgui {

namespace {

GLfloat transformMatrix[16];

// The vertex arrays of one OpenGL context. The windows' contexts share
// programs, buffers and textures, but not vertex array objects.
struct ContextVertexArrays {
    SDL_GLContext context = nullptr;
    GLuint square = 0;
    GLuint ellipse = 0;
    GLuint texture[2] = {};
    GLuint wideLines = 0;
};

std::list<ContextVertexArrays> contextVertexArrays;
ContextVertexArrays *lastVertexArrays = nullptr;

// The vertex arrays of the current context, created when first used
const ContextVertexArrays &vertexArrays() {
    auto context = SDL_GL_GetCurrentContext();
    if (lastVertexArrays && lastVertexArrays->context == context) {
        return *lastVertexArrays;
    }
    for (auto &arrays : contextVertexArrays) {
        if (arrays.context == context) {
            lastVertexArrays = &arrays;
            return arrays;
        }
    }
    auto &arrays = contextVertexArrays.emplace_back();
    arrays.context = context;
    squareProgram.createVertexArrays(
        arrays.square, arrays.ellipse, arrays.wideLines);
    textureProgram.createVertexArrays(arrays.texture);
    lastVertexArrays = &arrays;
    return arrays;
}

struct ViewportData {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

std::vector<ViewportData> viewportStack = {{0, 0, 0, 0}};

// Pixels of the drawable per unit of the draw functions: Application::Scale()
// and the screen's own scale (HiDPI)
double pixelScaleX = 1;
double pixelScaleY = 1;

// The viewports are in units of the draw functions, glViewport in pixels
void applyViewport(const ViewportData &v) {
    auto x = static_cast<int>(std::lround(v.x * pixelScaleX));
    auto y = static_cast<int>(std::lround(v.y * pixelScaleY));
    glViewport(x,
               y,
               static_cast<int>(std::lround((v.x + v.width) * pixelScaleX)) - x,
               static_cast<int>(std::lround((v.y + v.height) * pixelScaleY)) -
                   y);
}

double screenWidth() {
    return viewportStack.back().width;
}

double screenHeight() {
    return viewportStack.back().height;
}

struct colorDataStruct {
    GLfloat r, g, b, a;
};

void modelTransform(
    unsigned int pointer, vec p, double a, double scaleX, double scaleY) {
    modelMatrix(
        transformMatrix, p, a, scaleX, scaleY, screenWidth(), screenHeight());

    glUniformMatrix4fv(pointer, 1, GL_FALSE, transformMatrix);
}

// Draw lines wider than a pixel as triangles, a quad along each line:
// glLineWidth only draws lines one pixel wide in WebGL, in forward
// compatible core profiles and on macOS. The points are the shape's
// vertices (x, y pairs), transformed by location as in the shaders.
void drawWideLines(const float *location,
                   const GLfloat *vertices,
                   int count,
                   bool closed,
                   double width) {
    auto w = screenWidth();
    auto h = screenHeight();
    if (count < 2 || w <= 0 || h <= 0) {
        return;
    }

    struct Point {
        double x, y;
    };

    // To units of the draw functions, where the width is measured
    auto toUnits = [&](int i) {
        auto x = vertices[i * 2];
        auto y = vertices[i * 2 + 1];
        auto clipX = location[0] * x + location[4] * y + location[12];
        auto clipY = location[1] * x + location[5] * y + location[13];
        auto clipW = location[3] * x + location[7] * y + location[15];
        if (clipW == 0) {
            clipW = 1;
        }
        return Point{(clipX / clipW + 1) / 2 * w, (clipY / clipW + 1) / 2 * h};
    };

    auto triangles = std::vector<GLfloat>{};
    auto add = [&](double x, double y) {
        triangles.push_back(static_cast<GLfloat>(x / w * 2 - 1));
        triangles.push_back(static_cast<GLfloat>(y / h * 2 - 1));
    };

    // A loop of two points is the same line twice
    auto segments = (closed && count > 2) ? count : count - 1;
    for (int i = 0; i < segments; ++i) {
        auto a = toUnits(i);
        auto b = toUnits((i + 1) % count);
        auto length = std::hypot(b.x - a.x, b.y - a.y);
        if (length == 0) {
            continue;
        }
        auto nx = -(b.y - a.y) / length * width / 2;
        auto ny = (b.x - a.x) / length * width / 2;
        add(a.x + nx, a.y + ny);
        add(b.x + nx, b.y + ny);
        add(b.x - nx, b.y - ny);
        add(a.x + nx, a.y + ny);
        add(b.x - nx, b.y - ny);
        add(a.x - nx, a.y - ny);
    }
    if (triangles.empty()) {
        return;
    }

    static const GLfloat identity[16] = {
        1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

    glBindVertexArray(vertexArrays().wideLines);
    glBindBuffer(GL_ARRAY_BUFFER, squareProgram.wideLineBuffer);
    glBufferData(GL_ARRAY_BUFFER,
                 sizeof(GLfloat) * triangles.size(),
                 triangles.data(),
                 GL_STREAM_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glUniformMatrix4fv(squareProgram.pMvpMatrix, 1, GL_FALSE, identity);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(triangles.size() / 2));
}

// Draw the outline of a shape with the square program in use. The shape's
// vertex array is bound, and vertices are its first count points.
void drawOutline(const float *location,
                 const GLfloat *vertices,
                 int count,
                 GLenum mode,
                 const LineStyle &line) {
    glUniform4fv(squareProgram.pColor, 1, &line.r);
    if (line.width() < 1.5f) {
        // OpenGL rounds the width of (aliased) lines to whole pixels
        glDrawArrays(mode, 0, count);
    }
    else {
        drawWideLines(
            location, vertices, count, mode == GL_LINE_LOOP, line.width());
    }
}

} // namespace

void drawRect(
    double x, double y, double width, double hegiht, const class Paint *paint) {
    glBindVertexArray(vertexArrays().square);
    squareProgram.program->use();

    modelTransform(squareProgram.pMvpMatrix, {x, y}, 0, width, hegiht);

    if (paint->fill) {
        glUniform4fv(squareProgram.pColor, 1, &paint->fill.r);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    }
    if (paint->line) {
        drawOutline(transformMatrix,
                    squareProgram.vertices,
                    4,
                    GL_LINE_LOOP,
                    paint->line);
    }

    glBindVertexArray(0);
}

void drawRect(const float *location, const class Paint *paint) {
    glBindVertexArray(vertexArrays().square);
    squareProgram.program->use();

    glUniformMatrix4fv(squareProgram.pMvpMatrix, 1, GL_FALSE, location);

    if (paint->fill) {
        glUniform4fv(squareProgram.pColor, 1, &paint->fill.r);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    }
    if (paint->line) {
        drawOutline(
            location, squareProgram.vertices, 4, GL_LINE_LOOP, paint->line);
    }

    glBindVertexArray(0);
}

void drawTriangle(vec v1, vec v2, vec v3, const Paint *paint) {
    float location[16];
    triangleMatrix(location, v1, v2, v3, screenWidth(), screenHeight());

    drawTriangle(location, paint);
}

void drawTriangle(const float *location, const class Paint *paint) {
    glBindVertexArray(vertexArrays().square);
    squareProgram.program->use();

    glUniformMatrix4fv(squareProgram.pMvpMatrix, 1, GL_FALSE, location);

    if (paint->fill) {
        glUniform4fv(squareProgram.pColor, 1, &paint->fill.r);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 3);
    }
    if (paint->line) {
        drawOutline(
            location, squareProgram.vertices, 3, GL_LINE_LOOP, paint->line);
    }

    glBindVertexArray(0);
}

void drawTextureRect(const float *locationMatrix,
                     int textureId,
                     DrawStyle_t style) {
    int arrayIndex = (style & DrawStyle::CenterOrigo) ? 1 : 0;
    glBindVertexArray(vertexArrays().texture[arrayIndex]);

    textureProgram.program->use();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureId);
    glUniform1i(textureProgram.texture, 0); // GL_TEXTURE0 equals 0

    glUniformMatrix4fv(textureProgram.mvpMatrix, 1, GL_FALSE, locationMatrix);

    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

    glBindVertexArray(0);
}

void drawTextureRect(
    vec p, double a, double sx, double sy, int textureId, DrawStyle_t style) {
    int arrayIndex = (style & DrawStyle::CenterOrigo) ? 1 : 0;
    glBindVertexArray(vertexArrays().texture[arrayIndex]);

    textureProgram.program->use();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureId);
    glUniform1i(textureProgram.texture, 0); // GL_TEXTURE0 equals 0
    modelTransform(textureProgram.mvpMatrix, p, a, sx, sy);

    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);

    glBindVertexArray(0);
}

void drawEllipse(
    double x, double y, double width, double height, const class Paint *paint) {
    glBindVertexArray(vertexArrays().ellipse);

    squareProgram.program->use();

    modelTransform(squareProgram.pMvpMatrix, {x, y}, 0, width, height);

    if (paint->fill) {
        glUniform4fv(squareProgram.pColor, 1, &paint->fill.r);
        glDrawArrays(
            GL_TRIANGLE_FAN, 0, squareProgram.ellipseVertices.size() / 2);
    }
    if (paint->line) {
        drawOutline(transformMatrix,
                    squareProgram.ellipseVertices.data(),
                    squareProgram.ellipseVertices.size() / 2,
                    GL_LINE_LOOP,
                    paint->line);
    }

    glBindVertexArray(0);
}

void drawEllipse(const float *location, const class Paint *paint) {
    glBindVertexArray(vertexArrays().ellipse);

    squareProgram.program->use();

    glUniformMatrix4fv(squareProgram.pMvpMatrix, 1, GL_FALSE, location);

    if (paint->fill) {
        glUniform4fv(squareProgram.pColor, 1, &paint->fill.r);
        glDrawArrays(
            GL_TRIANGLE_FAN, 0, squareProgram.ellipseVertices.size() / 2);
    }
    if (paint->line) {
        drawOutline(location,
                    squareProgram.ellipseVertices.data(),
                    squareProgram.ellipseVertices.size() / 2,
                    GL_LINE_LOOP,
                    paint->line);
    }

    glBindVertexArray(0);
}

template <class T>
void drawLine(T *location, const Paint *paint) {
    glBindVertexArray(vertexArrays().square);
    squareProgram.program->use();

    glUniformMatrix4fv(
        squareProgram.pMvpMatrix, 1, GL_FALSE, (float *)location);

    if (paint->line) {
        drawOutline(reinterpret_cast<const float *>(location),
                    squareProgram.vertices,
                    2,
                    GL_LINE_LOOP,
                    paint->line);
    }

    glBindVertexArray(0);
}

void drawLine(
    double x1, double y1, double x2, double y2, const class Paint *paint) {
    drawLine(vec{x1, y1}, vec{x2, y2}, paint);
}

void drawLine(vec v1, vec v2, const class Paint *paint) {
    float location[16];
    lineMatrix(location, v1, v2, screenWidth(), screenHeight());

    drawLine(location, paint);
}

void setDimensions(int width, int height) {
    viewportStack.front() = {0, 0, width, height};

    // The window can have more pixels than units (--scale, HiDPI)
    pixelScaleX = 1;
    pixelScaleY = 1;
    if (auto window = SDL_GL_GetCurrentWindow()) {
        int drawableWidth = 0, drawableHeight = 0;
        SDL_GL_GetDrawableSize(window, &drawableWidth, &drawableHeight);
        if (width > 0 && height > 0 && drawableWidth > 0 &&
            drawableHeight > 0) {
            pixelScaleX = static_cast<double>(drawableWidth) / width;
            pixelScaleY = static_cast<double>(drawableHeight) / height;
        }
    }

    applyViewport(viewportStack.front());
}

void pushViewport(int x, int y, int width, int height) {
    viewportStack.push_back(
        {x, -y + (viewportStack.front().height - height), width, height});
    applyViewport(viewportStack.back());
}

void popViewport() {
    if (viewportStack.size() > 1) {
        viewportStack.pop_back();
    }
    applyViewport(viewportStack.back());
}

bool initDrawModule(double width, double height) {
    // The programs are created with the first window and shared by the
    // others
    if (!squareProgram.program) {
        squareProgram.init();
        textureProgram.init();
    }

    setDimensions(width, height);

    return true;
}

void setDepthEnabled(bool enabled) {
    if (enabled) {
        glEnable(GL_DEPTH_TEST);
    }
    else {
        glDisable(GL_DEPTH_TEST);
    }
}

void QuitDrawModule() {
    if (!squareProgram.program) {
        return;
    }
    squareProgram.release();
    textureProgram.release();
}

void releaseDrawContext(bool lastContext) {
    auto context = SDL_GL_GetCurrentContext();
    for (auto it = contextVertexArrays.begin(); it != contextVertexArrays.end();
         ++it) {
        if (it->context == context) {
            glDeleteVertexArrays(1, &it->square);
            glDeleteVertexArrays(1, &it->ellipse);
            glDeleteVertexArrays(1, &it->wideLines);
            glDeleteVertexArrays(2, it->texture);
            contextVertexArrays.erase(it);
            break;
        }
    }
    lastVertexArrays = nullptr;
    if (lastContext) {
        QuitDrawModule();
    }
}

void clear(float r, float g, float b, float a, bool depth) {
    glClearColor(r, g, b, a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT * depth);
}

} // namespace matgui
