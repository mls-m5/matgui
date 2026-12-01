/*
 * windowdata.h
 *
 *  Created on: 23 jan 2015
 *      Author: Mattias Larsson Sköld
 */

#pragma once

#include "../lib/sdlpp/include/sdlpp/window.hpp"
#include "matgui/window.h"
// The render backend's part of the window (see matgui.cpp)
#ifdef MATGUI_BACKEND_SDL
#include "backend/sdl/windowbackend.h"
#else
#include "backend/opengl/windowbackend.h"
#endif

namespace matgui {

struct Window::WindowData {
    sdl::Window window;
    // Declared after the window, so that it is destroyed before it
    WindowBackendData backend;
    Uint32 windowId = 0;
    //! Invalid: The window needs redrawing (when continuous updates = false)
    bool invalid = true;
    View *focused = nullptr;
};

} // namespace matgui
