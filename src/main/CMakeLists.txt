# --------------------------------------------------------
#
# CMakeLists file to compile RoyalCraps main
#
# --------------------------------------------------------

add_executable(${APP_EXEC}
    src/main.cpp
)

target_include_directories(${APP_EXEC}
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(${APP_EXEC}
    PUBLIC ${PROJ_COMPILE_OPTIONS}
)

target_link_libraries(${APP_EXEC}
    PRIVATE gen
    PRIVATE craps
    PRIVATE controller
    PRIVATE cui
    PRIVATE gui
    PRIVATE curses_dep
)

# Address Sanitizer flags
# add_library(asan_options INTERFACE)

# target_compile_options(asan_options INTERFACE
#     -fsanitize=address
#     -fno-omit-frame-pointer
#     -g
# )

# target_link_options(asan_options INTERFACE
#     -fsanitize=address
# )

# target_link_libraries(gen PRIVATE asan_options)
# target_link_libraries(craps PRIVATE asan_options)
# target_link_libraries(cui PRIVATE asan_options)
# target_link_libraries(controller PRIVATE asan_options)
# target_link_libraries(royalcraps PRIVATE asan_options)

#------------------

add_executable(ncurses-snippet
    src/snippets/ncurses-snippet.cpp
)

target_link_libraries(ncurses-snippet
    PRIVATE curses_dep
)

#------------------

add_executable(ncurses-animation
    src/snippets/ncurses-animation.cpp
)

target_link_libraries(ncurses-animation
    PRIVATE curses_dep
)

#------------------

add_executable(ncurses-dynamic-menu
    src/snippets/ncurses-dynamic-menu.cpp
)

target_link_libraries(ncurses-dynamic-menu
    PRIVATE curses_dep
)

#------------------

add_executable(ncurses-too-small-resize
    src/snippets/ncurses-too-small-resize.cpp
)

target_link_libraries(ncurses-too-small-resize
    PRIVATE curses_dep
)

#------------------




# add_executable(dialog-amount-entry
#     src/snippets/dialog-amount-entry.cpp
# )

# target_link_libraries(dialog-amount-entry
#     PRIVATE ncursesw
#     PRIVATE cui
# )

# --------------------------------------------------------

# What "install" installs, used by the release build.
include(install-rules)
