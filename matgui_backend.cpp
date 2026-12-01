
// SDL2 platform code that is shared by the render backends. The render
// backend itself (OpenGL or SDL_Renderer) is in src/backend/<backend>/ and is
// selected with the CMake option MATGUI_BACKEND.
#include "src/application.cpp"
#include "src/bitmapfont.cpp"
#include "src/bitmapfontcontent.cpp"
#include "src/files.cpp"
#include "src/font.cpp"
#include "src/fontview.cpp"
#include "src/keyutils.cpp"
#include "src/paint.cpp"
#include "src/texture.cpp"
#include "src/window.cpp"
