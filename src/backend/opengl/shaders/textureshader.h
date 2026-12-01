/*
 * plainshader.h
 *
 *  Created on: 24 jan 2015
 *      Author: Mattias Larsson Sköld
 */

#pragma once

#include "matgui/common-gl.h"
#include "matgui/shaderprogram.h"
#include <memory>

namespace matgui {

namespace TextureShader {

namespace {

const char *vertexCode = R"_(
#version 330 core
in vec4 aPosition;
in vec4 vtex;
uniform vec4 uColor;
uniform	 mat4	 mvp_matrix;	 // model-view-projection matrix
out vec4 fTex;

void main() {
        gl_Position = mvp_matrix * aPosition;
	//fColor = uColor;
	fTex = vec4(vtex.xy, 0,0);
}
)_";

const char *fragmentCode = R"_(
#version 330 core
in vec4 fTex;
uniform sampler2D texture1;
out vec4 fragColor;

void main() {
    // Not premultiplied: blending multiplies with alpha
    fragColor = texture(texture1, fTex.xy);
}
)_";

} // namespace

} // namespace TextureShader

// The program is shared by all windows; the vertex arrays are created for
// each context (see plainshader.h)
static struct {
    // GLint color;
    GLint vertices;
    GLint texcoords;
    GLint mvpMatrix;
    GLint texture;
    std::unique_ptr<ShaderProgram> program;

    enum { OrdinaryArray, CenderedArray, arrayEnd };

    const GLfloat colors[4] = {
        1.,
        1.,
        1.,
        1.,
    };

    void init() {
        program = std::make_unique<ShaderProgram>(TextureShader::vertexCode,
                                                  TextureShader::fragmentCode);
        debug_check_true(program->get(), "could not create texture program");

        vertices = program->attribute("aPosition");
        texcoords = program->attribute("vtex");
        // color = program->uniform("uColor");
        mvpMatrix = program->uniform("mvp_matrix");
        texture = program->uniform("texture1");

        program->use();
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    // Create the vertex arrays of the current context (from the square
    // program's vertex buffer)
    void createVertexArrays(GLuint (&vertexArrays)[arrayEnd]) const {
        glGenVertexArrays(
            2, vertexArrays); // Generating both vertexArrays at thes ame time

        for (int i = 0; i < 2; ++i) {
            glBindVertexArray(vertexArrays[i]);

            glBindBuffer(GL_ARRAY_BUFFER, squareProgram.vertexBuffer);
            if (i) {
                glVertexAttribPointer(
                    vertices,
                    2,
                    GL_FLOAT,
                    GL_FALSE,
                    0,
                    reinterpret_cast<void *>(squareProgram.centeredOffset));
            }
            else {
                glVertexAttribPointer(vertices, 2, GL_FLOAT, GL_FALSE, 0, 0);
            }
            glEnableVertexAttribArray(vertices);

            glVertexAttribPointer(texcoords,
                                  2,
                                  GL_FLOAT,
                                  GL_FALSE,
                                  0,
                                  0); // Set the texture coordinates
            glEnableVertexAttribArray(texcoords);
        }
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        // Blending is a context state
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    void release() {
        program.reset();
    }
} textureProgram;

} // namespace matgui
