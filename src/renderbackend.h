/*
 * renderbackend.h
 *
 * The functions that each render backend (src/backend/<name>/) implements
 * for the backend independent code (textures, fonts and windows).
 */

#pragma once

namespace matgui {

enum class TextureFilter {
    Linear,
    Nearest,
};

// Texture ids are the values that Texture::texture() returns and that
// drawTextureRect() takes. The OpenGL backend uses OpenGL texture names; the
// SDL backend uses handles into its own texture table. 0 is no texture.

// Create a texture from 8 bit RGBA pixels (width * height * 4 bytes, rows
// from the top). clampToEdge is for textures that are not a power of two in
// size (WebGL).
unsigned createRgbaTexture(const unsigned char *pixels,
                           int width,
                           int height,
                           TextureFilter filter,
                           bool clampToEdge);

// Replace the content (and size) of a texture created above
void updateRgbaTexture(unsigned texture,
                       const unsigned char *pixels,
                       int width,
                       int height);

void deleteTexture(unsigned texture);

void textureFilter(unsigned texture, TextureFilter filter);

// Only meaningful for OpenGL (binds the texture to GL_TEXTURE_2D)
void bindTexture(unsigned texture);

// Make alpha blending active for the next draw calls
void enableAlphaBlending();

} // namespace matgui
