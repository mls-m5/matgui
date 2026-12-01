/*
 * texturebackend.cpp
 *
 * Textures for the OpenGL backend: texture ids are OpenGL texture names
 */

#include "../../renderbackend.h"
#include "matgui/common-gl.h"
#include <SDL2/SDL_video.h>

namespace matgui {

namespace {

void setFilter(TextureFilter filter) {
    auto glFilter = (filter == TextureFilter::Nearest) ? GL_NEAREST : GL_LINEAR;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, glFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, glFilter);
}

} // namespace

unsigned createRgbaTexture(const unsigned char *pixels,
                           int width,
                           int height,
                           TextureFilter filter,
                           bool clampToEdge) {
    GLuint textureId = 0;

    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);

    if (clampToEdge) {
        // This is important for webgl otherwhise only a black box is drawn
        // for non pow2 size textures
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    setFilter(filter);

    glTexImage2D(GL_TEXTURE_2D,
                 0,
                 MATGUI_INTERNAL_TEXTURE_FORMAT,
                 width,
                 height,
                 0,
                 GL_RGBA,
                 GL_UNSIGNED_BYTE,
                 pixels);

    return textureId;
}

void updateRgbaTexture(unsigned texture,
                       const unsigned char *pixels,
                       int width,
                       int height) {
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D,
                 0,
                 MATGUI_INTERNAL_TEXTURE_FORMAT,
                 width,
                 height,
                 0,
                 GL_RGBA,
                 GL_UNSIGNED_BYTE,
                 pixels);
}

void deleteTexture(unsigned texture) {
    // Without a context (all windows are gone, or SDL has quit) the textures
    // were deleted with the last context
    if (!SDL_GL_GetCurrentContext()) {
        return;
    }
    glDeleteTextures(1, &texture);
}

void textureFilter(unsigned texture, TextureFilter filter) {
    glBindTexture(GL_TEXTURE_2D, texture);
    setFilter(filter);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void bindTexture(unsigned texture) {
    glBindTexture(GL_TEXTURE_2D, texture);
}

void enableAlphaBlending() {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

} // namespace matgui
