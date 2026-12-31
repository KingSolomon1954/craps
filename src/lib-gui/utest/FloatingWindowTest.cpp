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
    CHECK_FALSE(window.isHeld());

    CHECK(window.press({200.0f, 110.0f}));
    CHECK(window.isHeld());
    window.drag({250.0f, 130.0f});
    CHECK(window.area().position == sf::Vector2f{150.0f, 120.0f});
    CHECK(window.inside({160.0f, 140.0f}) == sf::Vector2f{10.0f, 20.0f});
    window.drag({-500.0f, -500.0f});
    CHECK(window.area().position == sf::Vector2f{0.0f, 0.0f});
    window.drag({5000.0f, 5000.0f});
    CHECK(window.area().position + window.area().size == Gui::TableLayout::screen);

    window.close();                                   // Lets go, too
    window.toggle();
    CHECK_FALSE(window.isHeld());
}

//----------------------------------------------------------------

TEST_CASE("FloatingWindow:the corner resizes it, and its contents")
{
    Gui::FloatingWindow window("Test", {{100.0f, 100.0f}, {400.0f, 300.0f}});
    window.setSmallest(0.6f);
    window.toggle();
    const sf::Vector2f end{498.0f, 398.0f};
    CHECK(window.press(end));
    CHECK(window.isHeld());
    window.drag(end - sf::Vector2f{80.0f, 60.0f});
    CHECK(window.scale() == doctest::Approx(0.8f));
    CHECK(window.area().position == sf::Vector2f{100.0f, 100.0f});
    CHECK(window.area().size.x == doctest::Approx(320.0f));
    CHECK(window.inside({180.0f, 180.0f}).x == doctest::Approx(100.0f));

    window.drag({0.0f, 0.0f});
    CHECK(window.scale() == doctest::Approx(0.6f));        // The smallest
    window.drag({5000.0f, 5000.0f});
    CHECK(window.area().position == sf::Vector2f{100.0f, 100.0f});
    CHECK(window.area().position.y + window.area().size.y <=
          doctest::Approx(Gui::TableLayout::screen.y));
    window.release();

    // The buttons are where they are drawn
    window.put({{0.0f, 0.0f}, 0.7f});
    CHECK(window.press(window.grip().getCenter()));
    window.release();
    CHECK(window.press(window.cross().getCenter()));
    CHECK_FALSE(window.isOpen());

    // Larger while it has to be, without forgetting the size
    window.toggle();
    window.put({{0.0f, 0.0f}, 0.7f});
    window.setSmallest(0.9f);
    CHECK(window.scale() == doctest::Approx(0.9f));
    CHECK(window.place().scale == doctest::Approx(0.7f));
    window.setSmallest(0.5f);
    CHECK(window.scale() == doctest::Approx(0.7f));

    window.put({{-900.0f, 9000.0f}, 50.0f});         // From a strange file
    CHECK(window.area().position.x >= 0.0f);
    CHECK(window.area().size.y <= doctest::Approx(Gui::TableLayout::screen.y));
}

//----------------------------------------------------------------
