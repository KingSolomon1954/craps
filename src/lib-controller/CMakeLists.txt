# -----------------------------------------------------------------
#
# CMakeLists file to compile library
#
# -----------------------------------------------------------------

find_package(cxxopts REQUIRED)
find_package(rang REQUIRED)
find_package(yaml-cpp REQUIRED)

add_library(controller STATIC
    src/configuration/ConfigManager.cpp
    src/configuration/ConfigCommandLine.cpp
    src/configuration/ConfigDefaults.cpp
    src/configuration/ConfigEnv.cpp
    src/configuration/ConfigFiles.cpp
    src/configuration/ConfigSeed.cpp
    src/configuration/StartChoices.cpp
    src/automation/AutoOdds.cpp
    src/core/BetFlags.cpp
    src/automation/BetExecutor.cpp
    src/automation/BetSpec.cpp
    src/automation/AutoRoller.cpp
    src/automation/AutoRollClock.cpp
    src/configuration/BuddyRollSettings.cpp
    src/automation/BuddyBrain.cpp
    src/automation/BuddyRunner.cpp
    src/automation/Strategy.cpp
    src/core/CrapsReaders.cpp
    src/core/EventHandler.cpp
    src/core/GameEvents.cpp
    src/core/GameMain.cpp
    src/core/Globals.cpp
    src/core/PlayerManager.cpp
    src/core/PlayerManifest.cpp
    src/core/PlayerPrefs.cpp
    src/automation/QuickBets.cpp
    src/core/Properties.cpp
    src/automation/LastFill.cpp
    src/core/TableManager.cpp
    src/core/TableManifest.cpp
    src/core/UndoBet.cpp
    src/core/UndoManager.cpp
    src/configuration/UserState.cpp
    src/configuration/YamlFile.cpp
)

target_include_directories(controller
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(controller
    PUBLIC gen
    PUBLIC craps
    PUBLIC cui
    PUBLIC gui
    PRIVATE cxxopts::cxxopts
    PRIVATE rang::rang
    PRIVATE yaml-cpp::yaml-cpp
)

target_compile_definitions(controller
    PRIVATE $<$<CONFIG:Debug>:
    POCO_LOG_DEBUG=1
    _DEBUG=1
    >
)

# -----------------------------------------------------------------
