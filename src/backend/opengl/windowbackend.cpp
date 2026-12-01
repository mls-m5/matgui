/*
 * windowbackend.cpp
 *
 * Window creation for the OpenGL backend
 */

#include "windowbackend.h"
#include "../lib/sdlpp/include/sdlpp/opengl.hpp"
#include "drawcontext.h"
#include "matgui/application.h"
#include "matgui/common-gl.h"
#include "matgui/draw.h"
#include <SDL2/SDL_video.h>
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace matgui {

namespace {

void checkSDLError(int line = -1) {

#ifndef NDEBUG
    const char *error = SDL_GetError();
    if (*error != '\0') {
        std::cout << "SDL Error: " << error << "\n";
        if (line != -1)
            std::cerr << " + line: " << line << "\n";
        SDL_ClearError();
    }
#else
    (void)line;
#endif
}

// The contexts of the windows that exist. All contexts share objects
// (programs, buffers and textures) with the first one.
std::vector<WindowBackendData *> liveContexts;

void makeAnyContextCurrent() {
    if (liveContexts.empty()) {
        SDL_GL_MakeCurrent(nullptr, nullptr);
    }
    else {
        auto data = liveContexts.front();
        SDL_GL_MakeCurrent(data->window, data->context);
    }
}

} // namespace

WindowBackendData::~WindowBackendData() {
    if (!context) {
        return;
    }
    SDL_GL_MakeCurrent(window, context);
    liveContexts.erase(
        std::find(liveContexts.begin(), liveContexts.end(), this));
    releaseDrawContext(liveContexts.empty());
    SDL_GL_DeleteContext(context);
    // Textures of views that are destroyed after the window are deleted in
    // another window's context (or not at all when there is none: they were
    // deleted with the last context)
    makeAnyContextCurrent();
}

void createBackendWindow(sdl::Window &window,
                         WindowBackendData &data,
                         const std::string &title,
                         int width,
                         int height,
                         bool resizable) {
#ifdef USING_GL2
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
    // Request opengl 3.2 context.
    sdl::gl::setAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    sdl::gl::setAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
    sdl::gl::setAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                          SDL_GL_CONTEXT_PROFILE_CORE);
#endif
    sdl::gl::setAttribute(SDL_GL_DOUBLEBUFFER, 1);
    sdl::gl::setAttribute(SDL_GL_DEPTH_SIZE, 24);

    if (Application::MSAA()) {
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1);
        SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, Application::MSAA());
    }

    // Create our window centered
    auto scale = Application::Scale();
    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN |
                   (resizable ? SDL_WINDOW_RESIZABLE : 0);
#ifndef __EMSCRIPTEN__
    // Draw with all the pixels of a HiDPI screen: the size of the window is
    // in screen units, the drawable (see setDimensions) can be larger
    flags |= SDL_WINDOW_ALLOW_HIGHDPI;
#endif
    window = sdl::Window(title.c_str(),
                         SDL_WINDOWPOS_CENTERED,
                         SDL_WINDOWPOS_CENTERED,
                         width * scale,
                         height * scale,
                         flags);
    if (!window) {
        throw std::runtime_error("failed to create sdl window");
    }

    checkSDLError(__LINE__);

#ifndef __EMSCRIPTEN__
    // Share programs, buffers and textures with the other windows: each
    // window has its own context, but there is one set of objects
    if (!liveContexts.empty()) {
        makeAnyContextCurrent();
        SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 1);
    }
    else {
        SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 0);
    }
#endif

    data.context = SDL_GL_CreateContext(window);
    if (!data.context) {
        throw std::runtime_error{
            std::string{"could not create OpenGL context: "} + SDL_GetError()};
    }
    data.window = window.get();
    liveContexts.push_back(&data);
    checkSDLError(__LINE__);

    // Windows needs to make the context current

    if (SDL_GL_MakeCurrent(window.get(), data.context)) {
        throw std::runtime_error("could not make SDL GL context active");
    }

#ifdef USING_GLEW
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cout << "Problems with glewInit" << std::endl;
    }
#endif

    // This makes our buffer swap synchronized with the monitor's vertical
    // refresh
    sdl::gl::setSwapInterval(1);
}

void makeBackendWindowCurrent(sdl::Window &window,
                              WindowBackendData &data,
                              int width,
                              int height) {
    SDL_GL_MakeCurrent(window, data.context);
    // Several windows share the draw functions' viewport
    setDimensions(width, height);
}

void presentBackendWindow(sdl::Window &window, WindowBackendData &) {
    window.swap();
}

} // namespace matgui
