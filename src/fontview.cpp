/*
 * fontview.cpp
 *
 *  Created on: 9 mars 2020
 *      Author: Mattias Larsson Sköld
 */

#include "matgui/fontview.h"
#include "cmath"
#include "fontdata.h"
#include "matgui/draw.h"
#include "renderbackend.h"

#ifdef USE_BITMAP_FONT
#include "matgui/bitmapfont.h"

#else

#include <SDL2/SDL_ttf.h>

#endif

namespace matgui {

#ifdef USE_BITMAP_FONT
using TextColor = ColorType;
#else
// matgui::ColorType (bitmapfont.h) can be seen here in the unity build
using TextColor = SDL_Color;
#endif

class FontView::FontViewData {
public:
    ~FontViewData() {
        if (texture) {
            deleteTexture(texture);
        }
    }

    void prepareRender(FontView &view) {
        if (view._text.empty())
            return;
        if (!view._font)
            return;

        if (view._needsUpdate) {
            // Create some variables.
#ifdef USE_BITMAP_FONT
            auto messageSurface = std::make_unique<BitmapFont>(view._text);
            auto pixels = [&] { return messageSurface->pixels.data(); };

            lineHeight = messageSurface->lineHeight;
            //            lineHeight = 0;

#else
            auto messageSurface = renderTtfText(
                static_cast<const FontType *>(view._font._data->font),
                view._text,
                color);
            if (!messageSurface) {
                return;
            }
            auto pixels = [&] {
                return static_cast<const unsigned char *>(
                    messageSurface->pixels);
            };

            // The bitmap font's line is a few pixels high and its baseline is
            // drawn at y. A ttf line is much higher: center it at y instead.
            lineHeight = messageSurface->h / 2;
#endif

            if (texture == 0) {
#ifdef USE_BITMAP_FONT
                auto filter = TextureFilter::Nearest;
#else
                auto filter = TextureFilter::Linear;
#endif
                texture = createRgbaTexture(pixels(),
                                            messageSurface->w,
                                            messageSurface->h,
                                            filter,
                                            true);
            }
            else {
                // the texture is already created
                updateRgbaTexture(
                    texture, pixels(), messageSurface->w, messageSurface->h);
            }

            view._width = messageSurface->w;
            view._height = messageSurface->h;

            view._needsUpdate = false;
        }
    }

    void render(FontView &view, double x, double y) {
        // An empty text has nothing to draw (the texture still holds the
        // text before it was emptied).
        if (view._text.empty()) {
            return;
        }
        prepareRender(view);

        //        if (alignment) {
        x += static_cast<double>(view.width() * (alignment - 1)) / 2.;
        //        }

        double scale = 1;

        drawTextureRect({std::round(x), std::round(y - lineHeight * scale)},
                        0,
                        view._width * scale,
                        view._height * scale,
                        texture,
                        DrawStyle::OrigoTopLeft);
    }

    void render(FontView &view, const float *m) {
        prepareRender(view);
        if (texture && !view._text.empty()) {
            drawTextureRect(m, texture, DrawStyle::CenterOrigo);
        }
    }

    unsigned texture = 0;
    TextColor color = {255, 255, 255, 255};
    FontView::Alignment alignment = FontView::Center;
    int lineHeight = 0;
};

FontView::FontView() : _data(std::make_unique<FontViewData>()) {
}

matgui::FontView::FontView(std::string text) : FontView() {
    this->text(text);
}

FontView::FontView(const FontView &f)
    : _width(f._width), _height(f._height), _font(f._font), _text(f._text),
      _needsUpdate(true), _data(std::make_unique<FontViewData>()) {
}

FontView &FontView::operator=(const FontView &f) {
    _width = f._width;
    _height = f._height;
    _font = f._font;
    _text = f._text;
    _needsUpdate = true;
    return *this;
}

FontView &FontView::operator=(FontView &&) = default;

FontView::FontView(FontView &&) = default;

FontView::~FontView() {
}

void FontView::draw(double x, double y) {
    _data->render(*this, x, y);
}

void FontView::draw(const float *m) {
    _data->render(*this, m);
}

void FontView::alignment(Alignment value) {
    _data->alignment = value;
}

matgui::FontView::Alignment FontView::alignment() {
    return _data->alignment;
}

} // namespace matgui
