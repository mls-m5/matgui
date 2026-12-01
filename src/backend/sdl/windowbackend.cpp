/*
 * windowbackend.cpp
 *
 * Window creation for the SDL backend
 */

#include "windowbackend.h"
#include "matgui/application.h"
#include "matgui/draw.h"
#include "sdlrender.h"
#include <stdexcept>

namespace matgui {

WindowBackendData::~WindowBackendData() {
    if (!renderer) {
        return;
    }
    if (sdlbackend::currentRenderer() == renderer) {
        sdlbackend::currentRenderer(nullptr);
    }
    sdlbackend::forgetRenderer(renderer);
    SDL_DestroyRenderer(renderer);
}

void createBackendWindow(sdl::Window &window,
                         WindowBackendData &data,
                         const std::string &title,
                         int width,
                         int height,
                         bool resizable) {
    // Create our window centered
    auto scale = Application::Scale();
    window =
        sdl::Window(title.c_str(),
                    SDL_WINDOWPOS_CENTERED,
                    SDL_WINDOWPOS_CENTERED,
                    static_cast<int>(static_cast<float>(width) * scale),
                    static_cast<int>(static_cast<float>(height) * scale),
                    SDL_WINDOW_SHOWN | (resizable ? SDL_WINDOW_RESIZABLE : 0));
    if (!window) {
        throw std::runtime_error("failed to create sdl window");
    }

    // Synchronized with the monitor's vertical refresh if the renderer can
    data.renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC);
    if (!data.renderer) {
        data.renderer = SDL_CreateRenderer(window, -1, 0);
    }
    if (!data.renderer) {
        throw std::runtime_error(
            std::string{"failed to create sdl renderer: "} + SDL_GetError());
    }

    SDL_SetRenderDrawBlendMode(data.renderer, SDL_BLENDMODE_BLEND);
    // The draw functions use unscaled coordinates
    SDL_RenderSetScale(data.renderer, scale, scale);

    sdlbackend::currentRenderer(data.renderer);
}

void makeBackendWindowCurrent(sdl::Window &,
                              WindowBackendData &data,
                              int width,
                              int height) {
    sdlbackend::currentRenderer(data.renderer);
    // Several windows share the draw functions' viewport
    setDimensions(width, height);
}

void presentBackendWindow(sdl::Window &, WindowBackendData &data) {
    SDL_RenderPresent(data.renderer);
}

} // namespace matgui
