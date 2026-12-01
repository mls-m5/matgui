
#include "matgui_backend.cpp"
#include "matgui_views.cpp"

// The render backend: OpenGL, or SDL_Renderer when MATGUI_BACKEND_SDL is
// defined (the CMake option MATGUI_BACKEND=sdl defines it)
#ifdef MATGUI_BACKEND_SDL
#include "src/backend/sdl/sdl.cpp"
#else
#include "src/backend/opengl/opengl.cpp"
#endif
