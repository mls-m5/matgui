/*
 * windowbackend.cpp
 *
 * Window creation for the OpenGL backend
 */

#include "windowbackend.h"
#include "../lib/sdlpp/include/sdlpp/opengl.hpp"
#include "matgui/application.h"
#include "matgui/common-gl.h"
#include <SDL2/SDL_video.h>
#include <iostream>
#include <stdexcept>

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

} // namespace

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
    window = sdl::Window(title.c_str(),
                         SDL_WINDOWPOS_CENTERED,
                         SDL_WINDOWPOS_CENTERED,
                         width * scale,
                         height * scale,
                         SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN |
                             (resizable ? SDL_WINDOW_RESIZABLE : 0));
    if (!window) {
        throw std::runtime_error("failed to create sdl window");
    }

    checkSDLError(__LINE__);

    data.context = SDL_GL_CreateContext(window);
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
                              int,
                              int) {
    SDL_GL_MakeCurrent(window, data.context);
}

void presentBackendWindow(sdl::Window &window, WindowBackendData &) {
    window.swap();
}

} // namespace matgui
