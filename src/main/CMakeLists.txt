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

# --------------------------------------------------------

# What "install" installs, used by the release build.
include(install-rules)
