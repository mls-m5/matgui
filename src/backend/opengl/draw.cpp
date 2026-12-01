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
#include "matgui/shaderprogram.h"

#define debug_check_true(cond, text)                                           \
    if (not(cond))                                                             \
        debug_print("%s: %s", #cond, text);

#include "shaders/plainshader.h"
#include "shaders/textureshader.h"

namespace matgui {

namespace {

GLfloat transformMatrix[16];
GLuint vertexArray = 0;

struct ViewportData {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};

std::vector<ViewportData> viewportStack = {{0, 0, 0, 0}};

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

} // namespace

void drawRect(
    double x, double y, double width, double hegiht, const class Paint *paint) {
    glBindVertexArray(squareProgram.vertexArray);
    squareProgram.program->use();

    modelTransform(squareProgram.pMvpMatrix, {x, y}, 0, width, hegiht);

    if (paint->fill) {
        glUniform4fv(squareProgram.pColor, 1, &paint->fill.r);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    }
    if (paint->line) {
        glLineWidth(paint->line.width());
        glUniform4fv(squareProgram.pColor, 1, &paint->line.r);
        glDrawArrays(GL_LINE_LOOP, 0, 4);
        glLineWidth(1);
    }

    glBindVertexArray(0);
}

void drawRect(const float *location, const class Paint *paint) {
    glBindVertexArray(squareProgram.vertexArray);
    squareProgram.program->use();

    glUniformMatrix4fv(squareProgram.pMvpMatrix, 1, GL_FALSE, location);

    if (paint->fill) {
        glUniform4fv(squareProgram.pColor, 1, &paint->fill.r);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    }
    if (paint->line) {
        glLineWidth(paint->line.width());
        glUniform4fv(squareProgram.pColor, 1, &paint->line.r);
        glDrawArrays(GL_LINE_LOOP, 0, 4);
        glLineWidth(1);
    }

    glBindVertexArray(0);
}

void drawTriangle(vec v1, vec v2, vec v3, const Paint *paint) {
    float location[16];
    triangleMatrix(location, v1, v2, v3, screenWidth(), screenHeight());

    drawTriangle(location, paint);
}

void drawTriangle(const float *location, const class Paint *paint) {
    glBindVertexArray(squareProgram.vertexArray);
    squareProgram.program->use();

    glUniformMatrix4fv(squareProgram.pMvpMatrix, 1, GL_FALSE, location);

    if (paint->fill) {
        glUniform4fv(squareProgram.pColor, 1, &paint->fill.r);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 3);
    }
    if (paint->line) {
        glLineWidth(paint->line.width());
        glUniform4fv(squareProgram.pColor, 1, &paint->line.r);
        glDrawArrays(GL_LINE_LOOP, 0, 3);
        glLineWidth(1);
    }

    glBindVertexArray(0);
}

void drawTextureRect(const float *locationMatrix,
                     int textureId,
                     DrawStyle_t style) {
    int arrayIndex = (style & DrawStyle::CenterOrigo) ? 1 : 0;
    glBindVertexArray(textureProgram.vertexArrays[arrayIndex]);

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
    glBindVertexArray(textureProgram.vertexArrays[arrayIndex]);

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
    glBindVertexArray(squareProgram.ellipseVertexArray);

    squareProgram.program->use();

    modelTransform(squareProgram.pMvpMatrix, {x, y}, 0, width, height);

    if (paint->fill) {
        glUniform4fv(squareProgram.pColor, 1, &paint->fill.r);
        glDrawArrays(
            GL_TRIANGLE_FAN, 0, squareProgram.ellipseVertices.size() / 2);
    }
    if (paint->line) {
        glLineWidth(paint->line.width());
        glUniform4fv(squareProgram.pColor, 1, &paint->line.r);
        glDrawArrays(GL_LINE_LOOP, 0, squareProgram.ellipseVertices.size() / 2);
    }

    glBindVertexArray(0);
}

void drawEllipse(const float *location, const class Paint *paint) {
    glBindVertexArray(squareProgram.ellipseVertexArray);

    squareProgram.program->use();

    glUniformMatrix4fv(squareProgram.pMvpMatrix, 1, GL_FALSE, location);

    if (paint->fill) {
        glUniform4fv(squareProgram.pColor, 1, &paint->fill.r);
        glDrawArrays(
            GL_TRIANGLE_FAN, 0, squareProgram.ellipseVertices.size() / 2);
    }
    if (paint->line) {
        glLineWidth(paint->line.width());
        glUniform4fv(squareProgram.pColor, 1, &paint->line.r);
        glDrawArrays(GL_LINE_LOOP, 0, squareProgram.ellipseVertices.size() / 2);
    }

    glBindVertexArray(0);
}

template <class T>
void drawLine(T *location, const Paint *paint) {
    glBindVertexArray(squareProgram.vertexArray);
    squareProgram.program->use();

    glUniformMatrix4fv(
        squareProgram.pMvpMatrix, 1, GL_FALSE, (float *)location);

    if (paint->line) {
        glLineWidth(paint->line.width());
        glUniform4fv(squareProgram.pColor, 1, &paint->line.r);
        glDrawArrays(GL_LINE_LOOP, 0, 2);
        glLineWidth(1);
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
    glViewport(0, 0, width, height);
}

void pushViewport(int x, int y, int width, int height) {
    viewportStack.push_back(
        {x, -y + (viewportStack.front().height - height), width, height});
    glViewport(x, viewportStack.back().y, width, height);
}

void popViewport() {
    if (viewportStack.size() > 1) {
        viewportStack.pop_back();
    }
    auto v = viewportStack.back();
    glViewport(v.x, v.y, v.width, v.height);
}

bool initDrawModule(double width, double height) {
    squareProgram.init();
    textureProgram.init();

    glGenVertexArrays(1, &vertexArray);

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
    squareProgram.program.reset();
    textureProgram.program.reset();
}

void clear(float r, float g, float b, float a, bool depth) {
    glClearColor(r, g, b, a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT * depth);
}

} // namespace matgui
