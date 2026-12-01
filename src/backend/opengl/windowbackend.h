/*
 * windowbackend.h
 *
 * The OpenGL backend's part of a window: an OpenGL context
 */

#pragma once

#include "../lib/sdlpp/include/sdlpp/window.hpp"
#include <string>

namespace matgui {

struct WindowBackendData {
    WindowBackendData() = default;
    WindowBackendData(const WindowBackendData &) = delete;
    WindowBackendData &operator=(const WindowBackendData &) = delete;
    // Deletes the context (and the draw module's objects in it)
    ~WindowBackendData();

    SDL_GLContext context = nullptr;
    SDL_Window *window = nullptr;
};

// Create the SDL window and its OpenGL context
void createBackendWindow(sdl::Window &window,
                         WindowBackendData &data,
                         const std::string &title,
                         int width,
                         int height,
                         bool resizable);

// Make the window the target of the draw functions. Width and height are the
// window's size in (scaled) pixels.
void makeBackendWindowCurrent(sdl::Window &window,
                              WindowBackendData &data,
                              int width,
                              int height);

// Show what has been drawn
void presentBackendWindow(sdl::Window &window, WindowBackendData &data);

} // namespace matgui
