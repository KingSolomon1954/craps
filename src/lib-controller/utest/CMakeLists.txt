# -----------------------------------------------------------------
#
# CMakeLists file to compile unit tests
#
# -----------------------------------------------------------------

add_executable(controller-ut
    utest-controller-main.cpp
    automation/BetExecutorTest.cpp
    configuration/ConfigCommandLineTest.cpp
    configuration/ConfigManagerTest.cpp
    configuration/ConfigSeedTest.cpp
    configuration/StartChoicesTest.cpp
    automation/LastFillTest.cpp
    core/MoneyRecorderTest.cpp
    core/PlayerManagerNameTest.cpp
    core/PlayerManifestTest.cpp
    core/PlayerPrefsTest.cpp
    automation/AutoOddsTest.cpp
    core/BetFlagsTest.cpp
    automation/AutoRollClockTest.cpp
    configuration/BuddyRollSettingsTest.cpp
    automation/BuddyBrainTest.cpp
    automation/StrategyTest.cpp
    automation/QuickBetsTest.cpp
    core/TableManifestTest.cpp
    core/TakeDownAllTest.cpp
    core/UndoManagerTest.cpp
    configuration/UserStateTest.cpp
    configuration/YamlFileTest.cpp
    configuration/FormatVersionTest.cpp
)

target_compile_definitions(controller-ut PRIVATE UNIT_TEST)
target_link_libraries(controller-ut
    PRIVATE controller
    PRIVATE gen
    PRIVATE doctest::doctest
)

doctest_discover_tests(controller-ut)

# -----------------------------------------------------------------
