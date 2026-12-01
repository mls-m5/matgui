/*
 * matgui.cpp
 *
 *  Created on: 23 jan 2015
 *      Author: Mattias Larsson Sköld
 */

#include <algorithm>
#include <memory>
#include <stdexcept>
#ifndef __ANDROID__

#include "../lib/sdlpp/include/sdlpp/events.hpp"
#include "../lib/sdlpp/include/sdlpp/sdl.hpp"
#include "../lib/sdlpp/include/sdlpp/timer.hpp"
#include "matgui/application.h"
#include "matgui/draw.h"
#include "matgui/window.h"
#include "texturelibrary.h"
#include "windowdata.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

namespace matgui {

Application *Application::_instance = nullptr;

struct Application::Impl {
    // Some global variables
    std::list<Window *> windows;
    Window *activeWindow = nullptr;
    float scale = 1.f;
    bool continuousUpdates = false;
    bool invalidateOnEvent = true;
    bool running = false;
    uint32_t lastTick = 0; // used to keep track of framerate
    int msaa = 0;

    std::unordered_map<size_t, std::unique_ptr<StateBase>> applicationState;

    // Callbacks may delete or hide windows, so a window pointer has to be
    // checked against the list again after user code has run
    bool hasWindow(const Window *window) const {
        return std::find(windows.begin(), windows.end(), window) !=
               windows.end();
    }

    void handleWindowEvents(Window *window,
                            const SDL_Event &event,
                            bool &redrawEvent) {
        switch (event.window.event) {
        case SDL_WINDOWEVENT_CLOSE:
            if (not window->onRequestClose() && hasWindow(window)) {
                window->hide();
            }
            break;
        case SDL_WINDOWEVENT_LEAVE:
            window->onPointerLeave();
            break;
        case SDL_WINDOWEVENT_RESIZED:
            window->onResize(event.window.data1, event.window.data2);
            break;
        case SDL_WINDOWEVENT_FOCUS_GAINED:
            activeWindow = window;
            break;
        case SDL_WINDOWEVENT_FOCUS_LOST:
            if (activeWindow == window) {
                activeWindow = nullptr;
            }
            break;
        default:
            redrawEvent = false;
        }
    }

    // One bit for each button, 0 for buttons that MouseButton does not have
    static MouseButton mouseButton(Uint8 button) {
        if (button < SDL_BUTTON_LEFT || button > SDL_BUTTON_X2) {
            return MouseButton(0);
        }
        return MouseButton(1 << (button - 1));
    }

    void handleOtherEvents(Window *window,
                           SDL_Event &event,
                           bool &redrawEvent) {
        switch (event.type) {
        case SDL_MOUSEMOTION: {
            auto &e = event.motion;
            window->onPointerMove(
                0, (double)e.x / scale, (double)e.y / scale, e.state);
            break;
        }

        case SDL_MOUSEBUTTONDOWN: {
            auto &e = event.button;
            auto button = mouseButton(e.button);
            window->onPointerDown(
                0, button, (double)e.x / scale, (double)e.y / scale);
            break;
        }

        case SDL_MOUSEBUTTONUP: {
            auto &e = event.button;
            auto button = mouseButton(e.button);
            window->onPointerUp(
                0, button, (double)e.x / scale, (double)e.y / scale);
            break;
        }

        case SDL_MOUSEWHEEL: {
            auto &e = event.wheel;
            window->onScroll(0, (double)e.x / scale, (double)e.y / scale);
            break;
        }

        case SDL_KEYDOWN: {
            auto &key = event.key;
            window->onKeyDown(key.keysym.sym,
                              key.keysym.scancode,
                              key.keysym.mod,
                              key.repeat);
            break;
        }

        case SDL_KEYUP: {
            auto &key = event.key;
            window->onKeyUp(key.keysym.sym,
                            key.keysym.scancode,
                            key.keysym.mod,
                            key.repeat);
            break;
        }

        case SDL_TEXTINPUT: {
            auto &text = event.text;
            window->onTextInput(text.text);
            break;
        }

        default:
            redrawEvent = false;
            break;
        }
    }
};

Application::Application(int argc, char **argv)
    : _impl{std::make_unique<Impl>()} {
    _instance = this;
    MatSig::setMainThread();

    if (_impl->running == true) {
        throw std::runtime_error(
            "Application already created in other part of program");
    }

    auto args = std::vector<std::string>{};
    if (argv && argc > 1) {
        args.assign(argv + 1, argv + argc);
    }

    for (size_t i = 0; i < args.size(); ++i) {
        auto arg = args.at(i);
        if (arg == std::string("--scale") && i + 1 < args.size()) {
            arg = args.at(++i);
            auto scale = stof(arg);
            if (!(scale > 0)) {
                throw std::invalid_argument("--scale must be positive");
            }
            _impl->scale = scale;
        }
    }

    if (sdl::init(SDL_INIT_VIDEO) < 0) {
        sdl::quit();
        throw std::runtime_error("could not initialize sdl video");
    }
}

void Application::quit() {
    impl()->running = false;
}

inline void Application::innerLoop() {
    auto newTime = SDL_GetTicks();
    auto passedTime = (double)(newTime - _impl->lastTick) / 1000.;
    _impl->lastTick = newTime;

    auto shouldRedraw = _impl->continuousUpdates;

    if (!shouldRedraw) {
        for (auto it : _impl->windows) {
            if (it->invalid()) {
                shouldRedraw = true;
            }
        }
    }

#ifndef __EMSCRIPTEN__
    if (!shouldRedraw && !_impl->continuousUpdates) {
        if (!shouldRedraw) {
            SDL_Delay(10); // Limit cpu usage on idle
        }
    }
#endif

    // A copy, since a frame callback may delete or hide windows
    auto windows = _impl->windows;
    for (auto it : windows) {
        if (!_impl->hasWindow(it)) {
            continue;
        }
        if (_impl->continuousUpdates || it->invalid()) {
            it->clear();
            it->frameUpdate.directCall(passedTime);
            if (!_impl->hasWindow(it)) {
                continue;
            }
            it->draw();
            it->swap();
            it->invalid(false);
        }
    }

    if (handleEvents()) {
        _impl->running = false;
#ifdef __EMSCRIPTEN__
        emscripten_cancel_main_loop();
#endif
        return;
    }

    MatSig::flushSignals();
}

void Application::saveState(size_t t, std::unique_ptr<StateBase> ptr) {
    impl()->applicationState[t] = std::move(ptr);
}

Application::StateBase *Application::stateImpl(size_t t) {
    auto &s = impl()->applicationState[t];
    return s.get();
}

Application::Impl *Application::impl() {
    return instance()->_impl.get();
}

void Application::mainLoop() {
    _impl->running = true;
    _impl->lastTick = sdl::getTicks();
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg(
        [](void *context) {
            static_cast<Application *>(context)->innerLoop();
        },
        this,
        0,
        true);
#else
    while (_impl->running) {
        innerLoop();
    }
#endif
}

Window *Application::getWindow(unsigned int w) {
    for (auto it : _impl->windows) {
        if (w == it->_windowData->windowId) {
            return it;
        }
    }
    return nullptr;
}

bool Application::handleEvents() {
    while (auto optEvent = sdl::pollEvent()) {
        auto event = *optEvent;
        if (event.type == SDL_QUIT) {
            return true;
        }

        auto window = getWindow(event.window.windowID);
        if (window) {
            bool redrawEvent =
                _impl
                    ->invalidateOnEvent; // If the event should trigger a redraw
            if (event.type == SDL_WINDOWEVENT) {
                _impl->handleWindowEvents(window, event, redrawEvent);
            }
            else {
                _impl->handleOtherEvents(window, event, redrawEvent);
            }
            // The event handlers may have deleted the window
            if (redrawEvent && _impl->hasWindow(window)) {
                window->invalidate();
            }
        }
    }
    return false;
}

Application::~Application() {
#ifndef __EMSCRIPTEN__
    // The loaded textures are deleted while the windows still exist
    clearTextureLibrary();
    QuitDrawModule();

    auto tmpWindowList =
        _impl->windows; // windows will start removing themselves from list
    for (auto it : tmpWindowList) {
        delete it;
    }
    _impl->windows.clear();

    sdl::quit();

    if (_instance == this) {
        _instance = nullptr;
    }
#endif
}

void Application::addWindow(class Window *window) {
    // show() on a shown window must not add it twice (it would be deleted
    // twice)
    if (std::find(_impl->windows.begin(), _impl->windows.end(), window) ==
        _impl->windows.end()) {
        _impl->windows.push_back(window);
    }
}

void Application::removeWindow(class Window *window) {
    _impl->windows.remove(window);
    if (_impl->activeWindow == window) {
        _impl->activeWindow = nullptr;
    }
    if (_impl->windows.empty()) {
        _instance->quit();
    }
}

float Application::Scale() {
    return impl()->scale;
}

int Application::MSAA() {
    return impl()->msaa;
}

void Application::MSAA(int numSamples) {
    impl()->msaa = numSamples;
}

void Application::Scale(float s) {
    impl()->scale = s;
}

void Application::ContinuousUpdates(bool state) {
    impl()->continuousUpdates = state;
}

void Application::InvalidateOnEvent(bool state) {
    impl()->invalidateOnEvent = state;
}

Application *Application::instance() {
    [[unlikely]] if (!_instance) {
        throw std::runtime_error{
            "Trying to access Application instance that is null"};
    }
    return _instance;
}

} // namespace matgui

#endif //__ANDROID__ block
