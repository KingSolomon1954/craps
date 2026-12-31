# -----------------------------------------------------------------
#
# CMakeLists file to compile unit tests
#
# -----------------------------------------------------------------

add_executable(craps-ut
    utest-lib-craps.cpp
    BankTest.cpp
    BetOddsTest.cpp
    BetStatsTest.cpp
    CrapsBetFlagsTest.cpp
    CrapsBetPart1Test.cpp
    CrapsBetPart2Test.cpp
    CrapsTableTest.cpp
    EnumBetNameTest.cpp
    PlayerTest.cpp
    ProgressiveBetTest.cpp
    ProgressiveBetsTest.cpp
    ProgressiveLadderTest.cpp
    ProgressiveMessagesTest.cpp
    ProgressiveOddsTest.cpp
    ProgressiveRulesTest.cpp
    ProgressiveTableTest.cpp
    RepeatersTest.cpp
    RollRecorderTest.cpp
    RollStatsTest.cpp
    SessionHistoryTest.cpp
    TableRulesTest.cpp
    TableStatsPart1Test.cpp
    TableStatsPart2Test.cpp
    TableStatsPart3Test.cpp
    TableStatsPart4Test.cpp
    TableStatsPart5Test.cpp
    TableStatsLongestTest.cpp
    RecordWatchTest.cpp
)

target_link_libraries(craps-ut
    PRIVATE craps
    PRIVATE gen
    PRIVATE doctest::doctest
)

target_compile_definitions(craps-ut PRIVATE UNIT_TEST)

doctest_discover_tests(craps-ut)

# -----------------------------------------------------------------
