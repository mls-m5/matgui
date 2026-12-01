/*
 * texturebackend.cpp
 *
 * Textures for the SDL backend.
 *
 * Texture ids are handles into a texture table (index + 1, 0 is no texture),
 * since the public api uses unsigned ints for textures (from OpenGL). Each
 * entry keeps its RGBA pixels and the SDL_Textures that are created from them
 * for each renderer (window) the texture is drawn in.
 */

#include "../../renderbackend.h"
#include "sdlrender.h"
#include <vector>

namespace matgui {

namespace {

struct RendererTexture {
    SDL_Renderer *renderer = nullptr;
    SDL_Texture *texture = nullptr;
};

struct TextureEntry {
    bool used = false;
    std::vector<unsigned char> pixels;
    int width = 0;
    int height = 0;
    TextureFilter filter = TextureFilter::Linear;
    std::vector<RendererTexture> textures;
};

struct TextureTable {
    std::vector<TextureEntry> entries;
    std::vector<unsigned> freeIds;
};

TextureTable &textureTable() {
    // Never destroyed: Texture objects with static storage duration (the
    // texture library for example) can release their textures after the
    // static variables in this file are destroyed
    static auto *table = new TextureTable{};
    return *table;
}

TextureEntry *findEntry(unsigned texture) {
    auto &entries = textureTable().entries;
    if (texture == 0 || texture > entries.size()) {
        return nullptr;
    }
    auto &entry = entries.at(texture - 1);
    return entry.used ? &entry : nullptr;
}

SDL_ScaleMode scaleMode(TextureFilter filter) {
    return (filter == TextureFilter::Nearest) ? SDL_ScaleModeNearest
                                              : SDL_ScaleModeLinear;
}

void setPixels(TextureEntry &entry,
               const unsigned char *pixels,
               int width,
               int height) {
    if (!pixels || width <= 0 || height <= 0) {
        entry.pixels.clear();
        entry.width = 0;
        entry.height = 0;
        return;
    }
    auto size = static_cast<size_t>(width) * static_cast<size_t>(height) * 4;
    entry.pixels.assign(pixels, pixels + size);
    entry.width = width;
    entry.height = height;
}

void destroyTextures(TextureEntry &entry) {
    for (auto &texture : entry.textures) {
        SDL_DestroyTexture(texture.texture);
    }
    entry.textures.clear();
}

} // namespace

namespace sdlbackend {

SDL_Texture *sdlTexture(unsigned texture, SDL_Renderer *renderer) {
    auto entry = findEntry(texture);
    if (!entry || !renderer || entry->pixels.empty()) {
        return nullptr;
    }

    for (auto &t : entry->textures) {
        if (t.renderer == renderer) {
            return t.texture;
        }
    }

    auto sdlTexture = SDL_CreateTexture(renderer,
                                        SDL_PIXELFORMAT_RGBA32,
                                        SDL_TEXTUREACCESS_STATIC,
                                        entry->width,
                                        entry->height);
    if (!sdlTexture) {
        return nullptr;
    }
    SDL_UpdateTexture(
        sdlTexture, nullptr, entry->pixels.data(), entry->width * 4);
    SDL_SetTextureBlendMode(sdlTexture, SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(sdlTexture, scaleMode(entry->filter));

    entry->textures.push_back({renderer, sdlTexture});
    return sdlTexture;
}

void forgetRenderer(SDL_Renderer *renderer) {
    for (auto &entry : textureTable().entries) {
        auto &textures = entry.textures;
        for (auto it = textures.begin(); it != textures.end();) {
            if (it->renderer == renderer) {
                SDL_DestroyTexture(it->texture);
                it = textures.erase(it);
            }
            else {
                ++it;
            }
        }
    }
}

} // namespace sdlbackend

unsigned createRgbaTexture(const unsigned char *pixels,
                           int width,
                           int height,
                           TextureFilter filter,
                           bool /*clampToEdge: SDL textures do not repeat*/) {
    auto &table = textureTable();

    unsigned id = 0;
    if (table.freeIds.empty()) {
        table.entries.emplace_back();
        id = static_cast<unsigned>(table.entries.size());
    }
    else {
        id = table.freeIds.back();
        table.freeIds.pop_back();
    }

    auto &entry = table.entries.at(id - 1);
    entry.used = true;
    entry.filter = filter;
    setPixels(entry, pixels, width, height);

    return id;
}

void updateRgbaTexture(unsigned texture,
                       const unsigned char *pixels,
                       int width,
                       int height) {
    auto entry = findEntry(texture);
    if (!entry) {
        return;
    }

    auto sameSize = (entry->width == width && entry->height == height);
    setPixels(*entry, pixels, width, height);

    if (sameSize && !entry->pixels.empty()) {
        for (auto &t : entry->textures) {
            SDL_UpdateTexture(
                t.texture, nullptr, entry->pixels.data(), width * 4);
        }
    }
    else {
        // Created again with the new size when drawn
        destroyTextures(*entry);
    }
}

void deleteTexture(unsigned texture) {
    auto entry = findEntry(texture);
    if (!entry) {
        return;
    }
    destroyTextures(*entry);
    *entry = {};
    textureTable().freeIds.push_back(texture);
}

void textureFilter(unsigned texture, TextureFilter filter) {
    auto entry = findEntry(texture);
    if (!entry) {
        return;
    }
    entry->filter = filter;
    for (auto &t : entry->textures) {
        SDL_SetTextureScaleMode(t.texture, scaleMode(filter));
    }
}

void bindTexture(unsigned) {
    // Textures are given to SDL_RenderGeometry, there is nothing to bind
}

void enableAlphaBlending() {
    // The SDL backend always draws with alpha blending
}

} // namespace matgui
