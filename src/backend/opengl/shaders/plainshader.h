/*
 * plainshader.h
 *
 *  Created on: 24 jan 2015
 *      Author: Mattias Larsson Sköld
 */

#pragma once

// #include "matgui/common-gl.h"
#include "../lib/sdlpp/include/sdlpp/opengl.hpp"
#include "glpp/gl-backend.hpp"
#include "matgui/matgui-constants.h"
#include "matgui/shaderprogram.h"
#include <memory>
#include <vector>

namespace matgui {

namespace PlainShader {

namespace {

const char *vertexCode = R"_(
#version 330 core
in vec4 aPosition;
uniform	 mat4	 mvp_matrix;	 // model-view-projection matrix

void main() {
        gl_Position = mvp_matrix * aPosition;
}
)_";

const char *fragmentCode = R"_(
#version 330 core
uniform vec4 uColor;
out vec4 fragColor;

void main() {
    fragColor = uColor;
}
)_";

} // namespace

} // namespace PlainShader

// The program and the buffers are shared by all windows (their OpenGL
// contexts share objects, see windowbackend.cpp). Vertex array objects are
// not shared between contexts, so createVertexArrays() is called once for
// each context.
static struct {
    // pointers to shader variables
    GLint pColor;
    GLint pPertices;
    GLint pMvpMatrix;
    std::unique_ptr<ShaderProgram> program;

    // Square vertices: the first four from the corner, the last four
    // centered
    GLfloat vertices[16] = {
        1.f,
        0.f,
        0.f,
        0.f,
        0.f,
        1.f,
        1.f,
        1.f,

        .5f,
        -.5f,
        -.5f,
        -.5f,
        -.5f,
        .5f,
        .5f,
        .5f,
    };
    // Where the centered vertices start in the buffer (in bytes)
    size_t centeredOffset = sizeof(GLfloat) * 8;

    std::vector<GLfloat> ellipseVertices;

    GLuint vertexBuffer = 0;
    GLuint ellipseBuffer = 0;
    // Lines wider than a pixel, drawn as triangles (filled for each draw)
    GLuint wideLineBuffer = 0;

    void init() {

        int count = 20;
        ellipseVertices.resize(count * 2);
        for (int i = 0; i < count; ++i) {
            auto a = (double)i / count * matgui::pi2;
            ellipseVertices.at(i * 2) = .5 + sin(a) / 2;
            ellipseVertices.at(i * 2 + 1) = .5 + cos(a) / 2;
        }

        program = std::make_unique<ShaderProgram>(PlainShader::vertexCode,
                                                  PlainShader::fragmentCode);
        // debug_check_true(program->get(), "could not create square program");
        glCall(program->use());
        // checkGlError("glUseProgram");

        pPertices = program->attribute("aPosition");
        pColor = program->uniform("uColor");
        pMvpMatrix = program->uniform("mvp_matrix");

        glGenBuffers(1, &vertexBuffer);
        glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
        glBufferData(
            GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        glGenBuffers(1, &ellipseBuffer);
        glBindBuffer(GL_ARRAY_BUFFER, ellipseBuffer);
        glBufferData(GL_ARRAY_BUFFER,
                     sizeof(GLfloat) * ellipseVertices.size(),
                     ellipseVertices.data(),
                     GL_STATIC_DRAW);

        glGenBuffers(1, &wideLineBuffer);

        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    // Create the vertex arrays of the current context
    void createVertexArrays(GLuint &square,
                            GLuint &ellipse,
                            GLuint &wideLines) const {
        glGenVertexArrays(1, &square);
        glBindVertexArray(square);
        glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
        glVertexAttribPointer(pPertices, 2, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(pPertices);

        glGenVertexArrays(1, &ellipse);
        glBindVertexArray(ellipse);
        glBindBuffer(GL_ARRAY_BUFFER, ellipseBuffer);
        glVertexAttribPointer(pPertices, 2, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(pPertices);

        glGenVertexArrays(1, &wideLines);
        glBindVertexArray(wideLines);
        glBindBuffer(GL_ARRAY_BUFFER, wideLineBuffer);
        glVertexAttribPointer(pPertices, 2, GL_FLOAT, GL_FALSE, 0, 0);
        glEnableVertexAttribArray(pPertices);

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    void release() {
        program.reset();
        glDeleteBuffers(1, &vertexBuffer);
        glDeleteBuffers(1, &ellipseBuffer);
        glDeleteBuffers(1, &wideLineBuffer);
        vertexBuffer = 0;
        ellipseBuffer = 0;
        wideLineBuffer = 0;
    }
} squareProgram;

} // namespace matgui
