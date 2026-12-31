//----------------------------------------------------------------
//
// File: FloatingWindowTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/TableLayout.h>
#include <gui/windows/FloatingWindow.h>
#include <doctest/doctest.h>

//----------------------------------------------------------------

TEST_CASE("FloatingWindow:moves by its title and stays on the screen")
{
    Gui::FloatingWindow window("Test", {{100.0f, 100.0f}, {400.0f, 300.0f}});
    CHECK_FALSE(window.press({200.0f, 110.0f}));      // Closed
    window.toggle();
    CHECK_FALSE(window.press({50.0f, 110.0f}));       // Beside it
    CHECK(window.press({200.0f, 300.0f}));            // Not on the title
    CHECK_FALSE(window.isMoving());

    CHECK(window.press({200.0f, 110.0f}));
    CHECK(window.isMoving());
    window.drag({250.0f, 130.0f});
    CHECK(window.area().position == sf::Vector2f{150.0f, 120.0f});
    CHECK(window.inside({160.0f, 140.0f}) == sf::Vector2f{10.0f, 20.0f});
    window.drag({-500.0f, -500.0f});
    CHECK(window.area().position == sf::Vector2f{0.0f, 0.0f});
    window.drag({5000.0f, 5000.0f});
    CHECK(window.area().position + window.area().size == Gui::TableLayout::screen);

    window.close();                                   // Lets go, too
    window.toggle();
    CHECK_FALSE(window.isMoving());
}

//----------------------------------------------------------------
