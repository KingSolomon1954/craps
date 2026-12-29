# -----------------------------------------------------------------
#
# CMakeLists file to compile library
#
# -----------------------------------------------------------------

find_package(SFML REQUIRED CONFIG)

add_library(gui STATIC
    src/GuiView.cpp
    src/core/GuiThread.cpp
    src/table/TableLayout.cpp
)

target_include_directories(gui
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(gui
    PUBLIC gen
    PUBLIC controller
    PUBLIC SFML::Graphics
)

# -----------------------------------------------------------------
