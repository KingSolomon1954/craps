# -----------------------------------------------------------------
#
# CMakeLists file to compile unit tests
#
# -----------------------------------------------------------------

add_executable(gui-ut
    utest-gui-main.cpp
    BetEntryTest.cpp
    BetMakerTest.cpp
    BetMenuTest.cpp
    BetPlanTest.cpp
    DicePageTest.cpp
    DiceThrowTest.cpp
    EntryWindowTest.cpp
    FloatingWindowTest.cpp
    FontsTest.cpp
    GamePagesTest.cpp
    GradientTest.cpp
    GuiMemoryTest.cpp
    GuiViewTest.cpp
    HandsTest.cpp
    HelpTest.cpp
    OffersTest.cpp
    RequestsTest.cpp
    RollCountdownTest.cpp
    RollMenuTest.cpp
    ProgressiveLayoutTest.cpp
    ProgressivePayoutsTest.cpp
    ScreenFitTest.cpp
    SeatMenuTest.cpp
    StatsTest.cpp
    ShownTableTest.cpp
    ThrowingHandTest.cpp
    TableLayoutTest.cpp
    TableStyleTest.cpp
    TableWatcherTest.cpp
    TakeDownItemsTest.cpp
    TopMenuTest.cpp
    WindowStackTest.cpp
    WordsTest.cpp
)

target_link_libraries(gui-ut
    PRIVATE gui
    PRIVATE doctest::doctest
)

target_compile_definitions(gui-ut PRIVATE UNIT_TEST)

doctest_discover_tests(gui-ut)

# -----------------------------------------------------------------
