# -----------------------------------------------------------------
#
# Finds the wide-character ncurses library and wraps it in one target,
# "curses_dep", that the project links in place of raw library names.
#
# Consumers get the include directories, the NCURSES_WIDECHAR define
# (the wide API is hidden in some headers without it, e.g. Alpine's)
# and the library to link. This works the same whether the library is
# a shared one from a -dev package or a static one (-static builds).
#
# -----------------------------------------------------------------

if(NOT TARGET curses_dep)
    # A fully static link (-static) cannot use a shared library, even
    # when a -dev package supplies a libncursesw.so symlink. Look for
    # the .a only, just while finding Curses.
    set(_curses_saved_suffixes ${CMAKE_FIND_LIBRARY_SUFFIXES})
    if(CMAKE_EXE_LINKER_FLAGS MATCHES "(^| )-static( |$)")
        set(CMAKE_FIND_LIBRARY_SUFFIXES .a)
    endif()

    set(CURSES_NEED_NCURSES TRUE)
    set(CURSES_NEED_WIDE    TRUE)
    find_package(Curses REQUIRED)

    set(CMAKE_FIND_LIBRARY_SUFFIXES ${_curses_saved_suffixes})

    add_library(curses_dep INTERFACE)
    target_include_directories(curses_dep INTERFACE ${CURSES_INCLUDE_DIRS})
    target_compile_definitions(curses_dep INTERFACE NCURSES_WIDECHAR=1)
    target_link_libraries(curses_dep INTERFACE ${CURSES_LIBRARIES})
endif()
