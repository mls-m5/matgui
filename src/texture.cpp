/*
 * texture.cpp
 *
 *  Created on: 23 jan 2015
 *      Author: Mattias Larsson Sköld
 */

#include "matgui/texture.h"

#include "matgui/debug.h"
#include "renderbackend.h"
#include "texturelibrary.h"
#ifndef DISABLE_TEXTURES
#include "SDL2/SDL_image.h"
#endif // DISABLE_TEXTURES
#include "matgui/draw.h"
#include <cstdint>
#include <map>
#include <memory>
#include <stdexcept>

namespace matgui {

namespace {

static std::map<std::string, Texture> loadedTextures;

static auto isTexturesInitialized = false;

static unsigned int createTextureFromFile(const std::string filename) {
#ifdef DISABLE_TEXTURES
    return 0;
#else

    if (!isTexturesInitialized) {
        IMG_Init(IMG_INIT_PNG);
        isTexturesInitialized = true;
    }

    std::unique_ptr<SDL_Surface, void (*)(SDL_Surface *)> surface(
        IMG_Load(filename.c_str()), SDL_FreeSurface);

    if (!surface) {
        debug_print("could not load file %s\n", filename.c_str());
        return 0;
    }

    if (surface->format->format != SDL_PIXELFORMAT_RGBA32) {
        //! Convert to a format from IMG_Load
        std::unique_ptr<SDL_Surface, void (*)(SDL_Surface *)> newSurface(
            SDL_ConvertSurfaceFormat(surface.get(), SDL_PIXELFORMAT_RGBA32, 0),
            SDL_FreeSurface);

        surface = std::move(newSurface);
        if (!surface) {
            debug_print("could not convert file %s\n", filename.c_str());
            return 0;
        }
    }

    // A RGBA32 surface has no padding between the rows
    return createRgbaTexture(
        static_cast<const unsigned char *>(surface->pixels),
        surface->w,
        surface->h,
        TextureFilter::Linear,
        false);
#endif
}

//! OpenGL reads width * height pixels from the vector
static void checkSize(size_t size, int width, int height) {
    if (width <= 0 || height <= 0 ||
        size < static_cast<size_t>(width) * static_cast<size_t>(height)) {
        throw std::invalid_argument{"too few pixels for the texture size"};
    }
}

static unsigned int createTextureFromPixels(
    const std::vector<Texture::Pixel> &pixels, int width, int height) {
#ifdef DISABLE_TEXTURES
    return 0;
#else
    checkSize(pixels.size(), width, height);
    return createRgbaTexture(
        &pixels[0].r, width, height, TextureFilter::Linear, false);
#endif
}

static unsigned int createGrayscaleFromPixels(
    const std::vector<float> &intensities, int width, int height) {
#ifdef DISABLE_TEXTURES
    return 0;
#else
    checkSize(intensities.size(), width, height);
    std::vector<Texture::Pixel> pixels;
    pixels.reserve(intensities.size());
    for (size_t i = 0; i < intensities.size(); ++i) {
        auto intensity = (unsigned char)255 * intensities[i];
        pixels.push_back(Texture::Pixel(intensity, intensity, intensity));
    }

    return createRgbaTexture(
        &pixels[0].r, width, height, TextureFilter::Linear, false);
#endif
}

} // namespace

void clearTextureLibrary() {
    loadedTextures.clear();
}

Texture::Texture() {
}

Texture::~Texture() {
}

void Texture::interpolation(Interpolation interpolation) {
#ifndef DISABLE_TEXTURES
    switch (interpolation) {
    case Interpolation::Linear:
        textureFilter(*this, TextureFilter::Linear);
        break;

    case Interpolation::Nearest:
        textureFilter(*this, TextureFilter::Nearest);
        break;
    }
#endif
}

void Texture::createBitmap(const std::vector<Pixel> &pixels,
                           int width,
                           int height,
                           std::string name) {
    if (!name.empty()) {
        auto find = loadedTextures.find(name);
        if (find == loadedTextures.end()) {
            texture(createTextureFromPixels(pixels, width, height));
            if (_texturePtr) {
                loadedTextures[name] = *this;
            }
        }
        else {
            *this = find->second;
        }
    }
    else {
        texture(createTextureFromPixels(pixels, width, height));
    }
}

void Texture::createGrayscale(const std::vector<float> &pixels,
                              int width,
                              int height,
                              std::string name) {
    if (!name.empty()) {
        auto find = loadedTextures.find(name);
        if (find == loadedTextures.end()) {
            texture(createGrayscaleFromPixels(pixels, width, height));
            if (_texturePtr) {
                loadedTextures[name] = *this;
            }
        }
        else {
            *this = find->second;
        }
    }
    else {
        texture(createGrayscaleFromPixels(pixels, width, height));
    }
}

Texture::Texture(const std::string filename, bool addToLibrary) {
    load(filename, addToLibrary);
}

void Texture::texture(unsigned int ptr) {
    clear();
    if (!ptr) {
        return; // Nothing to delete (for example a failed load)
    }
    auto deleter = [](const unsigned *id) {
#ifndef DISABLE_TEXTURES
        deleteTexture(*id);
#endif
        delete id;
    };
    _texturePtr = std::shared_ptr<const unsigned>(new unsigned{ptr}, deleter);
}

void Texture::load(const std::string filename, bool addToLibrary) {
    auto find = loadedTextures.find(filename);
    if (find == loadedTextures.end()) {
        texture(createTextureFromFile(filename));
        if (_texturePtr && addToLibrary) {
            loadedTextures[filename] = *this;
        }
    }
    else {
        *this = find->second;
    }
}

void Texture::bind() const {
    bindTexture(*this);
}

void Texture::unbind() {
    bindTexture(0);
}
} /* namespace matgui */
