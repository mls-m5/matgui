/*
 * Font.cpp
 *
 *  Created on: 23 jan 2015
 *      Author: Mattias Larsson Sköld
 */

#include "matgui/font.h"
#include "fontdata.h"
#include "matgui/application.h"
#include "matgui/draw.h"
#include "renderbackend.h"
#include <list>

namespace matgui {

struct FontDescriptionStruct {
    std::string filename;
    int size;
    FontType *font;
};

namespace {

// Font::draw keeps at most this many texts
constexpr size_t maxCachedTexts = 64;

struct FontState {
    std::list<FontDescriptionStruct> loadedFonts;
    bool isInitialized = false;
    std::string defaultFontPath = "font/Ubuntu-R.ttf";
};

// Render a text in white to a texture
FontData::CachedText renderText(const FontType *font, const std::string &text) {
    auto cached = FontData::CachedText{};

#ifdef USE_BITMAP_FONT
    (void)font;
    auto messageSurface = std::make_unique<BitmapFont>(text);
    auto pixels = [&] { return messageSurface->pixels.data(); };

#else
    auto messageSurface = renderTtfText(font, text, {255, 255, 255, 255});
    if (!messageSurface) {
        return cached;
    }

    auto pixels = [&] {
        return static_cast<const unsigned char *>(messageSurface->pixels);
    };
#endif

    cached.texture.texture(createRgbaTexture(pixels(),
                                             messageSurface->w,
                                             messageSurface->h,
                                             TextureFilter::Linear,
                                             true));
    cached.width = messageSurface->w;
    cached.height = messageSurface->h;
    return cached;
}

} // namespace

Font::Font(const std::string filename, int size) : Font() {
#ifdef USE_BITMAP_FONT
    (void)filename;
    (void)size;
    _data->font = (void *)-1; // some random non-null value
#else
    auto &loadedFonts = Application::state<FontState>().loadedFonts;
    FontDescriptionStruct *find = 0;
    for (auto &it : loadedFonts) {
        if (it.filename == filename and it.size == size) {
            find = &it;
        }
    }
    if (find) {
        _data->font = find->font;
    }
    else {
        _data->font = TTF_OpenFont(filename.c_str(), size);
        if (_data->font) {
            loadedFonts.push_back({filename, size, _data->font});
        }
    }
#endif
}

Font::Font() : _data(std::make_unique<FontData>()) {
    auto &state = Application::state<FontState>();
    if (!state.isInitialized) {
#ifndef USE_BITMAP_FONT
        TTF_Init();
#endif
        state.isInitialized = true;
    }
}

Font::Font(int size)
    : Font(Application::state<FontState>().defaultFontPath, size) {
}

Font::Font(const Font &font) : _data(std::make_unique<FontData>()) {
    _data->font = font._data->font;
}

Font::~Font() = default;

void Font::draw(double x, double y, const std::string &text, bool centered) {
    if (!_data->font) {
        return;
    }

    auto &cache = _data->cachedTexts;
    auto found = cache.find(text);
    if (found == cache.end()) {
        if (cache.size() >= maxCachedTexts) {
            cache.clear();
        }
        found = cache.emplace(text, renderText(_data->font, text)).first;
    }
    auto &cached = found->second;
    if (!cached.texture) {
        return;
    }

    enableAlphaBlending();
    drawTextureRect({x + cached.width * centered / 2, y, 0},
                    0,
                    cached.width,
                    cached.height,
                    cached.texture,
                    DrawStyle::CenterOrigo);
}

void Font::DefaultFontPath(std::string path) {
    Application::state<FontState>().defaultFontPath = path;
}

Font &Font::operator=(const Font &font) {
    _data->font = font._data->font;
    _data->cachedTexts.clear(); // Drawn with the old font
    return *this;
}

Font::operator bool() const {
    return bool(_data->font);
}

} // namespace matgui
