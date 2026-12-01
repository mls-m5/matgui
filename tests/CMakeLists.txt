
cmake_minimum_required(VERSION 3.22)

enable_testing()


add_executable(
    matgui-tests
    drawmatrix-test.cpp
    font-test.cpp
    sdlgeometry-test.cpp
    signal-test.cpp
    mls-unit-test/test_main.cpp
)

if (MATGUI_BACKEND STREQUAL "opengl")
    target_sources(matgui-tests PRIVATE shadertranslate-test.cpp)
endif()

target_include_directories(
    matgui-tests
    PRIVATE
    tests
    # Tests for internal headers
    ${PROJECT_SOURCE_DIR}/src
    ${PROJECT_SOURCE_DIR}/src/backend/sdl
)

add_test(
    NAME matgui-tests
    COMMAND matgui-tests
)

target_link_libraries(
    matgui-tests
    MatGui
    SDL2_image
)


