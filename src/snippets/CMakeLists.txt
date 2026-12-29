# --------------------------------------------------------
#
# CMakeLists file to compile snippets
#
# Small standalone programs for trying things out. They are
# not part of royalcraps and are not installed.
#
#   cui - ncurses snippets
#   gui - GUI snippets
#
# --------------------------------------------------------

if(BUILD_CUI)
    #------------------

    add_executable(ncurses-snippet
        cui/ncurses-snippet.cpp
    )

    target_link_libraries(ncurses-snippet
        PRIVATE curses_dep
    )

    #------------------

    add_executable(ncurses-animation
        cui/ncurses-animation.cpp
    )

    target_link_libraries(ncurses-animation
        PRIVATE curses_dep
    )

    #------------------

    add_executable(ncurses-animation-color
        cui/ncurses-animation-color.cpp
    )

    target_link_libraries(ncurses-animation-color
        PRIVATE curses_dep
    )

    #------------------

    add_executable(ncurses-dynamic-menu
        cui/ncurses-dynamic-menu.cpp
    )

    target_link_libraries(ncurses-dynamic-menu
        PRIVATE curses_dep
    )

    #------------------

    add_executable(ncurses-too-small-resize
        cui/ncurses-too-small-resize.cpp
    )

    target_link_libraries(ncurses-too-small-resize
        PRIVATE curses_dep
    )
endif()

#------------------

if(BUILD_GUI)
    find_package(SFML REQUIRED CONFIG)

    add_executable(sfml-window
        gui/sfml-window.cpp
    )

    target_link_libraries(sfml-window
        PRIVATE SFML::Graphics
    )

    #------------------

    add_executable(gui-table-picture
        gui/gui-table-picture.cpp
    )

    target_link_libraries(gui-table-picture
        PRIVATE gui
    )
endif()

#------------------

# add_executable(dialog-amount-entry
#     cui/dialog-amount-entry.cpp
# )

# target_link_libraries(dialog-amount-entry
#     PRIVATE ncursesw
#     PRIVATE cui
# )

# --------------------------------------------------------
