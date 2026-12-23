# --------------------------------------------------------
#
# CMakeLists file to compile lib-craps
#
# --------------------------------------------------------

find_package(yaml-cpp REQUIRED)
find_package(zeus_expected CONFIG REQUIRED)
find_package(fmt CONFIG REQUIRED)

add_library(craps STATIC
    src/Bank.cpp
    src/BankStats.cpp
    src/BetStats.cpp
    src/CrapsBet.cpp
    src/CrapsTable.cpp
    src/CrapsTablePart2.cpp
    src/Dice.cpp
    src/EnumBetName.cpp
    src/Player.cpp
    src/PlayerStats.cpp
    src/ProgressiveBet.cpp
    src/ProgressiveBets.cpp
    src/ProgressiveKind.cpp
    src/ProgressiveLadder.cpp
    src/ProgressiveMessages.cpp
    src/ProgressiveRules.cpp
    src/Repeaters.cpp
    src/RollStats.cpp
    src/SessionHistory.cpp
    src/RecordWatch.cpp
    src/TableStats.cpp
    src/TableRules.cpp
)

target_include_directories(craps
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(craps
    PUBLIC gen
    PUBLIC controller
    PUBLIC yaml-cpp::yaml-cpp
    PUBLIC fmt::fmt
    PUBLIC zeus::expected
)

target_compile_definitions(craps
    PRIVATE $<$<CONFIG:Debug>:
    POCO_LOG_DEBUG=1
    _DEBUG=1
    >
)

# --------------------------------------------------------
