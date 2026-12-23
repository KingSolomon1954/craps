# -----------------------------------------------------------------
#
# CMakeLists file to compile unit tests
#
# -----------------------------------------------------------------

add_executable(cui-ut
    utest-cui-main.cpp
    LineInputTest.cpp
    DeepHistoryDialogsTest.cpp
    MessageLogTest.cpp
    GameNarratorTest.cpp
    HelpTextTest.cpp
    LocationManagerTest.cpp
    StatsNavigatorTest.cpp
    StatsFormatTest.cpp
    StatsReportsTest.cpp
)

target_link_libraries(cui-ut
    PRIVATE cui
    PRIVATE doctest::doctest
)

doctest_discover_tests(cui-ut)

# -----------------------------------------------------------------
