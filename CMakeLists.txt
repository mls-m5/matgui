
cmake_minimum_required(VERSION 3.22)

project(MatGui)

enable_testing()

# The render backend (see src/renderbackend.h)
set(MATGUI_BACKEND opengl)

set(MATGUI_BACKEND_SOURCE src/backend/${MATGUI_BACKEND}/${MATGUI_BACKEND}.cpp)

if (EMSCRIPTEN)
    # Newer Emscripten builds real shared libraries (side modules), which a
    # normal program cannot link to.
    add_library(MatGui STATIC matgui.cpp ${MATGUI_BACKEND_SOURCE})
else()
    add_library(MatGui SHARED matgui.cpp ${MATGUI_BACKEND_SOURCE})
endif()

add_subdirectory(lib/sdlpp)
add_subdirectory(lib/glpp)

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
    glpp
    )

# MatGui uses image loading independently of its SDL wrapper.
if (EMSCRIPTEN)
    target_compile_options(MatGui PUBLIC -sUSE_SDL_IMAGE=2)
    target_link_options(MatGui PUBLIC -sUSE_SDL_IMAGE=2)
    # The windows ask for an OpenGL ES 3 context, which is WebGL 2.
    target_link_options(MatGui PUBLIC -sMAX_WEBGL_VERSION=2)
else()
    find_package(SDL2_image REQUIRED)
    target_link_libraries(MatGui SDL2_image::SDL2_image)
endif()

if(CMAKE_CXX_COMPILER MATCHES "/em\\+\\+(-[a-zA-Z0-9.])?$")
  message(" * C++ compiler: Emscripten")
  set(CMAKE_CXX_COMPILER_ID "Emscripten")
endif()

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Emscripten")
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
