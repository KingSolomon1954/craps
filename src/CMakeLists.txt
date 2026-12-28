# --------------------------------------------------------
#
# File: CMakeLists.txt
#
# Copyright (c) 2024 KingSolomon1954
#
# SPDX-License-Identifier: MIT
#
# --------------------------------------------------------

cmake_minimum_required(VERSION 3.20)

project("RoyalCraps"
    DESCRIPTION "Multiplayer dice game"
)
  
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED True)

set(PROJ_COMPILE_OPTIONS
    -Wall -Wextra -Werror -Werror=format-security
    -fstack-protector-strong
    -O3
  )

# Define DEBUG macro in Debug builds
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_definitions(DEBUG)
endif()  

# Which user interfaces to build. The GUI is off unless asked for, so the
# static console release needs no GUI libraries. The day to day "make" sets
# both from UI=cui, gui or both, see tools/submakes/cpp.mak
option(BUILD_CUI "Build the console program (ncurses)" ON)
option(BUILD_GUI "Build the graphical program (SFML)" OFF)

set(PROJECT_TOP ${PROJECT_SOURCE_DIR}/..)

list(APPEND CMAKE_MODULE_PATH
    ${PROJECT_TOP}/tools/cmake
)

include(gen)

add_subdirectory(lib-gen)
add_subdirectory(lib-gen/utest)
add_subdirectory(lib-craps)
add_subdirectory(lib-craps/utest)
add_subdirectory(lib-controller)
add_subdirectory(lib-controller/utest)
if(BUILD_CUI)
    add_subdirectory(lib-cui)
    add_subdirectory(lib-cui/utest)
endif()
if(BUILD_GUI)
    add_subdirectory(lib-gui)
    add_subdirectory(lib-gui/utest)
endif()
add_subdirectory(main)
add_subdirectory(main/utest)
add_subdirectory(snippets)

# -----------------------------------------------------------------
