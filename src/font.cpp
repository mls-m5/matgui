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

// Unoptimized function to draw text, consider to use fontview instead to buffer
// data
void renderText(const FontType *font,
                unsigned char r,
                unsigned char g,
                unsigned char b,
                double x,
                double y,
                double z,
                const std::string &text,
                int alignment);

namespace {

struct FontState {
    std::list<FontDescriptionStruct> loadedFonts;
    bool isInitialized = false;
    std::string defaultFontPath = "font/Ubuntu-R.ttf";
};

} // namespace

void renderText(const FontType *font,
                unsigned char r,
                unsigned char g,
                unsigned char b,
                double x,
                double y,
                double z,
                const std::string &text,
                int alignment) {
    if (!font)
        return;
    enableAlphaBlending();

    // Create some variables.
#ifdef USE_BITMAP_FONT
    (void)r;
    (void)g;
    (void)b;
    auto messageSurface = std::make_unique<BitmapFont>(text);
    auto pixels = [&] { return messageSurface->pixels.data(); };

#else
    auto messageSurface = renderTtfText(font, text, {r, g, b, 255});
    if (!messageSurface) {
        return;
    }

    auto pixels = [&] {
        return static_cast<const unsigned char *>(messageSurface->pixels);
    };
#endif

    // Create a texture just for this text
    auto texture = createRgbaTexture(pixels(),
                                     messageSurface->w,
                                     messageSurface->h,
                                     TextureFilter::Linear,
                                     true);

    drawTextureRect({x + messageSurface->w * alignment / 2, y, z},
                    0,
                    messageSurface->w,
                    messageSurface->h,
                    texture,
                    DrawStyle::CenterOrigo);

    // Clean up.

    deleteTexture(texture);
}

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
    renderText(_data->font, 255, 255, 255, x, y, 0, text, centered);
}

void Font::DefaultFontPath(std::string path) {
    Application::state<FontState>().defaultFontPath = path;
}

Font &Font::operator=(const Font &font) {
    _data->font = font._data->font;
    return *this;
}

Font::operator bool() const {
    return bool(_data->font);
}

} // namespace matgui
