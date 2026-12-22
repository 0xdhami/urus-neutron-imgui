cmake_minimum_required(VERSION 3.21)
project(NEUTRON VERSION 1.0 LANGUAGES CXX RC)
if(NOT WIN32)
    message(FATAL_ERROR "The desktop host requires Windows and Direct3D 11.")
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_library(imgui STATIC
    vendor/imgui/imgui.cpp
    vendor/imgui/imgui_draw.cpp
    vendor/imgui/imgui_tables.cpp
    vendor/imgui/imgui_widgets.cpp
    vendor/imgui/backends/imgui_impl_dx11.cpp
    vendor/imgui/backends/imgui_impl_win32.cpp)
target_include_directories(imgui PUBLIC vendor/imgui vendor/imgui/backends)
target_compile_definitions(imgui PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
target_link_libraries(imgui PUBLIC d3d11 dxgi d3dcompiler dwmapi user32 gdi32)

add_library(menu STATIC src/menu.cpp src/widgets.cpp src/tools.cpp src/details.cpp src/cards.cpp src/color.cpp src/icons.cpp src/assets.cpp)
target_link_libraries(menu PUBLIC imgui windowscodecs ole32)
target_include_directories(menu PUBLIC src)

add_executable(NEUTRON WIN32 src/main.cpp assets/resources.rc)
target_link_libraries(NEUTRON PRIVATE menu shell32)
target_include_directories(NEUTRON PRIVATE assets vendor/imgui)
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT NEUTRON)
option(NEUTRON_BUILD_TESTS "Build headless menu interaction and layout tests" OFF)
if(NEUTRON_BUILD_TESTS)
    enable_testing()
    add_executable(menu_tests tests/menu_tests.cpp assets/resources.rc)
    target_include_directories(menu_tests PRIVATE assets vendor/imgui)
    target_link_libraries(menu_tests PRIVATE menu)
    add_test(NAME menu_tests COMMAND menu_tests)
    set_tests_properties(menu_tests PROPERTIES TIMEOUT 45)
endif()
if(MSVC)
    target_compile_options(menu PRIVATE /W4 /WX /permissive- /utf-8)
    target_compile_options(NEUTRON PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4;/WX;/permissive-;/utf-8>)
endif()
