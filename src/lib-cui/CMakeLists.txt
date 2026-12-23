# -----------------------------------------------------------------
#
# CMakeLists file to compile library
#
# -----------------------------------------------------------------

add_library(cui STATIC
    src/CuiMain.cpp
    src/bases/SurfaceBase.cpp
    src/core/CuiReceiver.cpp
    src/core/CuiSender.cpp
    src/core/CuiThread.cpp
    src/core/CuiUtils.cpp
    src/core/GameNarrator.cpp
    src/core/HelpText.cpp
    src/core/LineInput.cpp
    src/core/MessageLog.cpp
    src/core/StatsFormat.cpp
    src/core/StatsLines.cpp
    src/core/StatsNavigator.cpp
    src/core/StatsReports.cpp
    src/core/WorkOrderDispatcher.cpp
    src/dialogs/DialogBetAmount.cpp
    src/dialogs/DialogConfirm.cpp
    src/dialogs/DialogDeepRollHistory.cpp
    src/dialogs/DialogDeepPointHistory.cpp
    src/dialogs/DialogProgressiveBets.cpp
    src/dialogs/DialogError.cpp
    src/dialogs/DialogMessage.cpp
    src/dialogs/DialogPicker.cpp
    src/dialogs/DialogQuickBetsSetAdd.cpp
    src/dialogs/DialogTextInput.cpp
    src/layouts/LayoutCrapsScreen.cpp
    src/managers/CarrierBet.cpp
    src/managers/ColorManager.cpp
    src/managers/LocationManager.cpp
    src/managers/OperationManager.cpp
    src/managers/SurfaceManager.cpp
    src/menus/MenuBetFlags.cpp
    src/menus/MenuBetting.cpp
    src/menus/MenuProgressive.cpp
    src/menus/MenuControl.cpp
    src/menus/MenuHelp.cpp
    src/menus/MenuConfigure.cpp
    src/menus/MenuOddsBet.cpp
    src/menus/MenuPivot.cpp
    src/menus/MenuPlayers.cpp
    src/menus/MenuStats.cpp
    src/menus/MenuTable.cpp
    src/menus/MenuNavBarViews.cpp
    src/operations/AutoOddsOperations.cpp
    src/operations/BetFlagsOperation.cpp
    src/operations/BetOperations.cpp
    src/operations/ProgressiveOperations.cpp
    src/operations/Operation.cpp
    src/operations/PlayerOperations.cpp
    src/operations/QuickBetsOperations.cpp
    src/operations/QuitOperation.cpp
    src/operations/SettingsOperations.cpp
    src/operations/StatsOperations.cpp
    src/operations/TableOperations.cpp
    src/panels/PlayerAreaAllPlayers.cpp
    src/panels/PlayerAreaOnePlayer.cpp
    src/panels/WindowAnimation.cpp
    src/panels/WindowHouseBrief.cpp
    src/panels/WindowMessageArea.cpp
    src/panels/WindowNavBar.cpp
    src/panels/WindowPlayerArea.cpp
    src/panels/WindowPlayerBrief.cpp
    src/panels/WindowRollHistory.cpp
    src/panels/WindowTitleBar.cpp
    src/screens/ScreenCrapsTable.cpp
    src/screens/ScreenStats.cpp
)

target_include_directories(cui
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(cui
    PUBLIC gen controller curses_dep
)

target_compile_definitions(cui
    PRIVATE $<$<CONFIG:Debug>:
    POCO_LOG_DEBUG=1
    _DEBUG=1
    >
)

# -----------------------------------------------------------------
