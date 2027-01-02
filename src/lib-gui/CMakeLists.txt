# -----------------------------------------------------------------
#
# CMakeLists file to compile library
#
# -----------------------------------------------------------------

find_package(SFML REQUIRED CONFIG)

add_library(gui STATIC
    src/GuiView.cpp
    src/animation/DiceScene.cpp
    src/animation/DiceShow.cpp
    src/animation/DiceThrow.cpp
    src/animation/HandDrawing.cpp
    src/animation/HandMotion.cpp
    src/animation/PlayerHands.cpp
    src/animation/ThrowView.cpp
    src/animation/Turn.cpp
    src/core/Browser.cpp
    src/core/DesktopWindow.cpp
    src/core/GuiMemory.cpp
    src/core/GuiThread.cpp
    src/core/HelpWindow.cpp
    src/core/HotKey.cpp
    src/core/Requests.cpp
    src/core/ScreenFit.cpp
    src/core/StatsSource.cpp
    src/core/StatsWindow.cpp
    src/core/TableWatcher.cpp
    src/draw/Backdrop.cpp
    src/draw/Canvas.cpp
    src/draw/Chip.cpp
    src/draw/Die.cpp
    src/help/HelpScreen.cpp
    src/help/QuickStartPages.cpp
    src/help/ReferencePages.cpp
    src/menus/Menu.cpp
    src/model/Hands.cpp
    src/model/Offers.cpp
    src/model/RollCountdown.cpp
    src/model/Roster.cpp
    src/model/ShownDice.cpp
    src/model/ShownRepeats.cpp
    src/model/ShownStats.cpp
    src/model/ShownTable.cpp
    src/stats/BetsPage.cpp
    src/stats/DicePage.cpp
    src/stats/HandsPage.cpp
    src/stats/MoneyPage.cpp
    src/stats/NumbersPage.cpp
    src/stats/RepeatsPage.cpp
    src/stats/SessionsPage.cpp
    src/stats/StatsParts.cpp
    src/stats/StatsScreen.cpp
    src/stats/StreaksPage.cpp
    src/style/Fonts.cpp
    src/style/Gradient.cpp
    src/style/TableStyle.cpp
    src/table/AnimationItems.cpp
    src/table/BetEntry.cpp
    src/table/BetMaker.cpp
    src/table/BetMenu.cpp
    src/table/BetPlan.cpp
    src/table/BetStatsPanel.cpp
    src/table/BetTip.cpp
    src/table/Bets.cpp
    src/table/BuddyPages.cpp
    src/table/ChipStrip.cpp
    src/table/DeepRolls.cpp
    src/table/FlagItems.cpp
    src/table/FormatItems.cpp
    src/table/HandItems.cpp
    src/table/HotKeys.cpp
    src/table/HousePanel.cpp
    src/table/PlayerItems.cpp
    src/table/PlayerPages.cpp
    src/table/PointPanel.cpp
    src/table/ProgressiveBoard.cpp
    src/table/ProgressiveLayout.cpp
    src/table/ProgressivePayouts.cpp
    src/table/QuickBetEditor.cpp
    src/table/QuickBetItems.cpp
    src/table/RollButton.cpp
    src/table/RollHistory.cpp
    src/table/RollMenu.cpp
    src/table/SeatMenu.cpp
    src/table/Seats.cpp
    src/table/TableLayout.cpp
    src/table/TablePages.cpp
    src/table/TableScreen.cpp
    src/table/TakeDownItems.cpp
    src/table/TipsSwitch.cpp
    src/table/TopMenu.cpp
    src/table/Words.cpp
    src/windows/EntryWindow.cpp
    src/windows/FloatingWindow.cpp
    src/windows/WindowStack.cpp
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
