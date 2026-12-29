# --------------------------------------------------------
#
# CMakeLists file to compile RoyalCraps main
#
# --------------------------------------------------------

# The two programs differ only in the View they start.

if(BUILD_CUI)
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
        PRIVATE curses_dep
    )
endif()

# Its name while in development. See "Two Programs" in the design document.
if(BUILD_GUI)
    add_executable(royalcraps-gui
        src/main-gui.cpp
    )

    target_compile_options(royalcraps-gui
        PUBLIC ${PROJ_COMPILE_OPTIONS}
    )

    target_link_libraries(royalcraps-gui
        PRIVATE gen
        PRIVATE craps
        PRIVATE controller
        PRIVATE gui
    )

    # The compiler is newer than the one most systems have, so its runtime
    # libraries go in the program. It then runs outside the container too.
    target_link_options(royalcraps-gui
        PRIVATE -static-libstdc++ -static-libgcc
    )
endif()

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

# --------------------------------------------------------

# What "install" installs, used by the release build. The GUI is not
# installed yet.
if(BUILD_CUI)
    include(install-rules)
endif()
