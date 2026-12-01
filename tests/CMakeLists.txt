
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



# Draws in windows and reads the pixels back: needs a display (Xvfb), else
# the test is skipped
if (MATGUI_BACKEND STREQUAL "opengl")
    add_executable(matgui-gl-tests gl-window-test.cpp)
    target_include_directories(matgui-gl-tests PRIVATE tests)
    target_link_libraries(matgui-gl-tests MatGui SDL2_image)
    target_compile_definitions(
        matgui-gl-tests
        PRIVATE
        MATGUI_TEST_FONT="${PROJECT_SOURCE_DIR}/demos/font/Ubuntu-R.ttf")
    add_test(NAME matgui-gl-tests COMMAND matgui-gl-tests)
    set_tests_properties(matgui-gl-tests PROPERTIES SKIP_RETURN_CODE 77)
endif()
