# SPDX-License-Identifier: GPL-3.0-or-later
# CCRandomScreensaver - Copyright (C) 2026 Markus Debus, CITRO Computer
#
# Build file for Visual Studio (MSVC) and MinGW-w64.
# The result is CCRandomScreensaver.scr (a Windows GUI executable with the
# .scr extension). See README.md for build instructions.

cmake_minimum_required(VERSION 3.20)

project(CCRandomScreensaver VERSION 1.0.2 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(CCRandomScreensaver WIN32
    src/main.cpp
    src/Common.cpp
    src/Settings.cpp
    src/ScreensaverList.cpp
    src/ChildSaver.cpp
    src/SaverModes.cpp
    src/ConfigDialog.cpp
    res/CCRandomScreensaver.rc
)

# Screensavers are executables with the extension .scr.
set_target_properties(CCRandomScreensaver PROPERTIES SUFFIX ".scr")

# res/ holds resource.h and version.h (used by C++ and the resource compiler).
target_include_directories(CCRandomScreensaver PRIVATE res src)

target_compile_definitions(CCRandomScreensaver PRIVATE
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
    _WIN32_WINNT=0x0A00 WINVER=0x0A00)

target_link_libraries(CCRandomScreensaver PRIVATE comctl32 shell32 user32 gdi32 advapi32)

if(MSVC)
    target_compile_options(CCRandomScreensaver PRIVATE /W4 /utf-8 /permissive-)
    # The manifest is embedded via the .rc file; no second one from the linker.
    target_link_options(CCRandomScreensaver PRIVATE /MANIFEST:NO)
    # Static C/C++ runtime: no Visual C++ Redistributable needed.
    set_property(TARGET CCRandomScreensaver PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
else()
    target_compile_options(CCRandomScreensaver PRIVATE -Wall -Wextra)
    target_link_options(CCRandomScreensaver PRIVATE -municode -static -static-libgcc -static-libstdc++)
endif()
