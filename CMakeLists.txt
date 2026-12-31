cmake_minimum_required(VERSION 3.20)
project(MeiInjector VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(MeiInjector WIN32
    src/main.cpp
    src/app/Application.cpp
    src/core/ConfigStore.cpp
    src/core/ProcessInjector.cpp
    src/ui/MainWindow.cpp
    src/ui/SakuraRenderer.cpp
    src/ui/TrayIcon.cpp
    resources/MeiInjector.rc
)

target_include_directories(MeiInjector PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/resources"
)

target_compile_definitions(MeiInjector PRIVATE
    UNICODE
    _UNICODE
    NOMINMAX
)

if(MSVC)
    target_compile_options(MeiInjector PRIVATE /W4 /utf-8)
endif()

target_link_libraries(MeiInjector PRIVATE
    user32
    gdi32
    gdiplus
    shell32
    comdlg32
    advapi32
    dwmapi
    uxtheme
)
