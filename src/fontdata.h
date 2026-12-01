#pragma once

#ifdef USE_BITMAP_FONT
#include "matgui/bitmapfont.h"

typedef void FontType;

#else

#include <SDL2/SDL_ttf.h>
#include <memory>
#include <string>

typedef TTF_Font FontType;

namespace matgui {

using TtfSurface = std::unique_ptr<SDL_Surface, void (*)(SDL_Surface *)>;

// Render text as RGBA32 pixels (bytes r, g, b, a, no row padding), the
// format that the textures are created from. Returns null for empty text.
inline TtfSurface renderTtfText(const FontType *font,
                                const std::string &text,
                                SDL_Color color) {
    auto surface = TtfSurface{nullptr, SDL_FreeSurface};
    if (!font || text.empty()) {
        return surface;
    }
    surface.reset(TTF_RenderUTF8_Blended(
        const_cast<TTF_Font *>(font), text.c_str(), color));
    if (surface && (surface->format->format != SDL_PIXELFORMAT_RGBA32 ||
                    surface->pitch != surface->w * 4)) {
        surface.reset(
            SDL_ConvertSurfaceFormat(surface.get(), SDL_PIXELFORMAT_RGBA32, 0));
    }
    return surface;
}

} // namespace matgui

#endif

namespace matgui {

class FontData {
public:
    FontType *font = nullptr;
};

} // namespace matgui
