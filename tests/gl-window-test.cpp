// Tests of the OpenGL backend that draw in real windows and read the pixels
// back. They need a display (for example Xvfb); without one the test is
// skipped (exit code 77).

#include "matgui/application.h"
#include "matgui/common-gl.h"
#include "matgui/draw.h"
#include "matgui/font.h"
#include "matgui/paint.h"
#include "matgui/texture.h"
#include "matgui/window.h"
#include "mls-unit-test/unittest.h"
#include <SDL2/SDL.h>
#include <memory>
#include <vector>

using namespace matgui;

namespace {

struct Rgba {
    int r = 0, g = 0, b = 0, a = 0;
};

// A pixel of the current window's back buffer, y from the top, in pixels
Rgba readPixel(int x, int y) {
    int width = 0, height = 0;
    SDL_GL_GetDrawableSize(SDL_GL_GetCurrentWindow(), &width, &height);
    unsigned char data[4] = {};
    glReadPixels(x, height - 1 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, data);
    return {data[0], data[1], data[2], data[3]};
}

Paint fillPaint(float r, float g, float b) {
    auto paint = Paint{};
    paint.fill.color(r, g, b);
    paint.line.style(DrawStyle::None);
    return paint;
}

// Start drawing a window with a black background
void begin(Window &window) {
    window.clear();
    matgui::clear(0, 0, 0, 1);
}

} // namespace

TEST_SUIT_BEGIN(MatguiGlWindow)

TEST_CASE("two windows draw with their own context") {
    auto first = std::make_unique<Window>("first", 100, 80);
    auto second = std::make_unique<Window>("second", 60, 40);

    for (int i = 0; i < 2; ++i) { // Twice: the contexts switch back and forth
        auto red = fillPaint(1, 0, 0);
        begin(*first);
        red.drawRect(0, 0, 100, 80);
        auto p = readPixel(50, 40);
        ASSERT_EQ(p.r, 255);
        ASSERT_EQ(p.g, 0);
        ASSERT_EQ(glGetError(), GL_NO_ERROR);

        auto green = fillPaint(0, 1, 0);
        begin(*second);
        green.drawEllipse(0, 0, 60, 40);
        p = readPixel(30, 20);
        ASSERT_EQ(p.g, 255);
        ASSERT_EQ(p.r, 0);
        ASSERT_EQ(glGetError(), GL_NO_ERROR);
    }

    // The first window works after the second is gone
    second.reset();
    auto blue = fillPaint(0, 0, 1);
    begin(*first);
    blue.drawRect(0, 0, 100, 80);
    ASSERT_EQ(readPixel(10, 10).b, 255);
    ASSERT_EQ(glGetError(), GL_NO_ERROR);
}

TEST_CASE("a texture can be drawn in every window") {
    auto first = std::make_unique<Window>("first", 40, 40);
    auto texture = Texture{};
    // Created while the first window's context is current
    texture.createBitmap({Texture::Pixel{0, 0, 255}}, 1, 1);
    auto second = std::make_unique<Window>("second", 40, 40);

    for (auto window : {first.get(), second.get()}) {
        begin(*window);
        drawTextureRect({0, 0}, 0, 40, 40, texture, DrawStyle::OrigoTopLeft);
        auto p = readPixel(20, 20);
        ASSERT_EQ(p.b, 255);
        ASSERT_EQ(p.r, 0);
        ASSERT_EQ(glGetError(), GL_NO_ERROR);
    }
}

TEST_CASE("textures can outlive the windows") {
    auto texture = Texture{};
    texture.texture(0);
    ASSERT_EQ(texture.texture(), 0u);

    {
        auto window = std::make_unique<Window>("first", 40, 40);
        texture.createBitmap({Texture::Pixel{255, 0, 0}}, 1, 1);
        ASSERT_TRUE(texture.texture() != 0);
    }
    // No window and no context: the texture went with the context, and
    // releasing it does nothing
    ASSERT_TRUE(SDL_GL_GetCurrentContext() == nullptr);
    texture.clear();

    // A new window gets new programs
    auto window = std::make_unique<Window>("second", 40, 40);
    texture.createBitmap({Texture::Pixel{255, 0, 0}}, 1, 1);
    begin(*window);
    drawTextureRect({0, 0}, 0, 40, 40, texture, DrawStyle::OrigoTopLeft);
    ASSERT_EQ(readPixel(20, 20).r, 255);
    ASSERT_EQ(glGetError(), GL_NO_ERROR);
}

TEST_CASE("--scale draws in the whole window") {
    Application::Scale(2);
    auto window = std::make_unique<Window>("scaled", 50, 40);
    Application::Scale(1);

    auto red = fillPaint(1, 0, 0);
    begin(*window);
    // The lower right quarter of the window, in units of the draw functions
    red.drawRect(25, 20, 25, 20);
    ASSERT_EQ(readPixel(90, 70).r, 255);
    ASSERT_EQ(readPixel(60, 50).r, 255);
    ASSERT_EQ(readPixel(40, 30).r, 0);
    ASSERT_EQ(readPixel(10, 10).r, 0);

    // Viewports are scaled too
    auto green = fillPaint(0, 1, 0);
    pushViewport(0, 20, 25, 20); // The lower left quarter
    green.drawRect(0, 0, 25, 20);
    popViewport();
    ASSERT_EQ(readPixel(10, 70).g, 255);
    ASSERT_EQ(readPixel(48, 50).g, 255);
    ASSERT_EQ(readPixel(52, 50).g, 0);
    ASSERT_EQ(readPixel(10, 30).g, 0);
    ASSERT_EQ(glGetError(), GL_NO_ERROR);
}

TEST_CASE("half transparent textures are blended once") {
    auto window = std::make_unique<Window>("alpha", 40, 40);
    auto texture = Texture{};
    texture.createBitmap({Texture::Pixel{255, 255, 255, 128}}, 1, 1);

    begin(*window);
    drawTextureRect({0, 0}, 0, 40, 40, texture, DrawStyle::OrigoTopLeft);
    // Half of the white on black, not a quarter
    auto p = readPixel(20, 20);
    ASSERT_GT(p.r, 120);
    ASSERT_LT(p.r, 136);
    ASSERT_EQ(glGetError(), GL_NO_ERROR);
}

TEST_CASE("Font::draw draws the same text the same way again") {
    auto window = std::make_unique<Window>("font", 80, 40);
    // The path is only used with SDL2_ttf (MATGUI_TTF_FONT)
    auto font = Font{MATGUI_TEST_FONT, 30};
    ASSERT_TRUE(font);

    auto whitePixels = [] {
        auto count = 0;
        for (int y = 0; y < 40; ++y) {
            for (int x = 0; x < 80; ++x) {
                count += readPixel(x, y).r > 0;
            }
        }
        return count;
    };

    begin(*window);
    font.draw(40, 20, "hej", true);
    auto first = whitePixels();
    ASSERT_GT(first, 10);

    begin(*window);
    font.draw(40, 20, "hej", true); // From the cache
    ASSERT_EQ(whitePixels(), first);

    begin(*window);
    font.draw(40, 20, "hej hej", true);
    ASSERT_GT(whitePixels(), first);
    ASSERT_EQ(glGetError(), GL_NO_ERROR);
}

TEST_CASE("wide lines are drawn as triangles") {
    auto window = std::make_unique<Window>("lines", 60, 50);
    auto paint = Paint{};
    paint.line.color(1, 1, 1);
    paint.line.width(4);

    begin(*window);
    paint.drawRect(10, 10, 40, 20);
    // Two pixels on each side of the left edge
    ASSERT_EQ(readPixel(8, 20).r, 255);
    ASSERT_EQ(readPixel(11, 20).r, 255);
    ASSERT_EQ(readPixel(13, 20).r, 0);
    ASSERT_EQ(readPixel(6, 20).r, 0);
    ASSERT_EQ(readPixel(30, 20).r, 0); // Not filled

    paint.drawLine(5, 42, 55, 42);
    ASSERT_EQ(readPixel(30, 40).r, 255);
    ASSERT_EQ(readPixel(30, 43).r, 255);
    ASSERT_EQ(readPixel(30, 45).r, 0);
    ASSERT_EQ(readPixel(30, 38).r, 0);
    ASSERT_EQ(glGetError(), GL_NO_ERROR);
}

// The two tests below run the main loop until no window is left, so they
// come last

TEST_CASE("a close callback may delete its window") {
    auto *window = new Window("closed", 40, 30);
    window->closeSignal.connect([&window]() -> bool {
        delete window;
        return false; // The application would hide the window otherwise
    });
    window->clear(); // Makes its window current, to get its id
    auto event = SDL_Event{};
    event.type = SDL_WINDOWEVENT;
    event.window.event = SDL_WINDOWEVENT_CLOSE;
    event.window.windowID = SDL_GetWindowID(SDL_GL_GetCurrentWindow());
    SDL_PushEvent(&event);
    Application::instance()->mainLoop(); // Ends when no window is left
}

TEST_CASE("frame callbacks may delete windows") {
    Application::ContinuousUpdates(true);
    auto *first = new Window("first", 40, 30);
    auto *second = new Window("second", 40, 30);
    int frames = 0;
    first->frameUpdate.connect([&](double) {
        ++frames;
        delete second; // Later in the window list
        delete first;  // Itself, last since it owns this function
    });
    second->frameUpdate.connect([&](double) { ++frames; });
    Application::instance()->mainLoop(); // Ends when no window is left
    Application::ContinuousUpdates(false);
    ASSERT_EQ(frames, 1);
}

TEST_SUIT_END

int main(int argc, char **argv) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        SDL_Log("no display, skipping: %s", SDL_GetError());
        return 77;
    }
    auto app = Application{argc, argv};
    return unittest::Tests::instance().run(argc, argv);
}
