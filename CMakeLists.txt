
cmake_minimum_required(VERSION 3.22)

project(MatGui)

enable_testing()

# The render backend: "opengl" draws with OpenGL 3.2 / OpenGL ES 3 shaders,
# "sdl" draws with SDL_Renderer (SDL >= 2.0.18) and does not use OpenGL.
set(MATGUI_BACKEND opengl CACHE STRING "Render backend: opengl or sdl")
set_property(CACHE MATGUI_BACKEND PROPERTY STRINGS opengl sdl)
if (NOT MATGUI_BACKEND MATCHES "^(opengl|sdl)$")
    message(FATAL_ERROR "MATGUI_BACKEND must be opengl or sdl, not ${MATGUI_BACKEND}")
endif()

# Text is drawn with the built in bitmap font unless this is set
option(MATGUI_TTF_FONT "Draw text with SDL2_ttf (default font font/Ubuntu-R.ttf)" OFF)

set(MATGUI_BACKEND_SOURCE src/backend/${MATGUI_BACKEND}/${MATGUI_BACKEND}.cpp)

if (EMSCRIPTEN)
    # Newer Emscripten builds real shared libraries (side modules), which a
    # normal program cannot link to.
    add_library(MatGui STATIC matgui.cpp ${MATGUI_BACKEND_SOURCE})
else()
    add_library(MatGui SHARED matgui.cpp ${MATGUI_BACKEND_SOURCE})
endif()

add_subdirectory(lib/sdlpp)
if (MATGUI_BACKEND STREQUAL "opengl")
    add_subdirectory(lib/glpp)
endif()

target_include_directories(
    MatGui
    PUBLIC
       include
       ${OPENGL_INCLUDE_DIR}
       SDL2_image
    PRIVATE
       src
       src/backend/${MATGUI_BACKEND}
    )

target_link_libraries(
    MatGui
    sdlpp
    )

if (MATGUI_BACKEND STREQUAL "opengl")
    target_link_libraries(MatGui glpp)
    target_compile_definitions(MatGui PUBLIC MATGUI_BACKEND_OPENGL=1)
else()
    target_compile_definitions(MatGui PUBLIC MATGUI_BACKEND_SDL=1)
endif()

if (MATGUI_TTF_FONT)
    target_compile_definitions(MatGui PUBLIC USE_TTF_FONT=1)
    if (EMSCRIPTEN)
        target_compile_options(MatGui PUBLIC -sUSE_SDL_TTF=2)
        target_link_options(MatGui PUBLIC -sUSE_SDL_TTF=2)
    else()
        find_package(SDL2_ttf REQUIRED)
        target_link_libraries(MatGui SDL2_ttf::SDL2_ttf)
    endif()
endif()

# MatGui uses image loading independently of its SDL wrapper.
if (EMSCRIPTEN)
    target_compile_options(MatGui PUBLIC -sUSE_SDL_IMAGE=2)
    target_link_options(MatGui PUBLIC -sUSE_SDL_IMAGE=2)
    if (MATGUI_BACKEND STREQUAL "opengl")
        # The windows ask for an OpenGL ES 3 context, which is WebGL 2.
        target_link_options(MatGui PUBLIC -sMAX_WEBGL_VERSION=2)
    endif()
else()
    find_package(SDL2_image REQUIRED)
    target_link_libraries(MatGui SDL2_image::SDL2_image)
endif()

if(CMAKE_CXX_COMPILER MATCHES "/em\\+\\+(-[a-zA-Z0-9.])?$")
  message(" * C++ compiler: Emscripten")
  set(CMAKE_CXX_COMPILER_ID "Emscripten")
endif()

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Emscripten" AND MATGUI_BACKEND STREQUAL "opengl")
find_package(OpenGL REQUIRED)
target_link_libraries(MatGui ${OPENGL_LIBRARIES})
endif()


target_compile_features(MatGui PRIVATE cxx_std_17)


if (NOT NO_BUILD_TESTING)
    add_subdirectory(tests)
endif()

if (NOT NO_BUILD_DEMOS)
    add_subdirectory(demos)
endif()
