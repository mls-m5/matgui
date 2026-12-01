/*
 * windowdata.h
 *
 *  Created on: 23 jan 2015
 *      Author: Mattias Larsson Sköld
 */

#pragma once

#include "../lib/sdlpp/include/sdlpp/window.hpp"
#include "matgui/window.h"
#include "windowbackend.h" // From src/backend/<backend>/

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
