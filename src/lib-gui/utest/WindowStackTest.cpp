//----------------------------------------------------------------
//
// File: WindowStackTest.cpp
//
//----------------------------------------------------------------

#include <gui/windows/WindowStack.h>
#include <doctest/doctest.h>

//----------------------------------------------------------------

TEST_CASE("WindowStack:the one clicked last is in front")
{
    Gui::WindowStack stack({{"One", {{100.0f, 100.0f}, {400.0f, 300.0f}}},
                            {"Two", {{300.0f, 200.0f}, {400.0f, 300.0f}}}});
    const sf::Vector2f both{400.0f, 300.0f}, onlyOne{150.0f, 300.0f};
    CHECK_FALSE(stack.front());
    CHECK_FALSE(stack.press(both));
    stack.closeFront();                               // Nothing to close

    stack.toggle(1);
    stack.toggle(0);                                  // Opens in front
    CHECK(stack.front() == 0u);
    CHECK(stack.under(both) == 0u);
    CHECK(stack.press({600.0f, 400.0f}) == 1u);
    CHECK(stack.under(both) == 1u);
    CHECK(stack.press(both) == 1u);
    CHECK(stack.press(onlyOne) == 0u);
    CHECK(stack.under(both) == 0u);

    // Only the one that is held moves
    CHECK(stack.press({150.0f, 110.0f}) == 0u);
    CHECK(stack.isHeld());
    stack.drag({160.0f, 130.0f});
    CHECK(stack.at(0).area().position == sf::Vector2f{110.0f, 120.0f});
    CHECK(stack.at(1).area().position == sf::Vector2f{300.0f, 200.0f});
    stack.release();
    CHECK_FALSE(stack.isHeld());

    stack.toggle(1);                                  // Behind, so it comes forward
    CHECK(stack.at(1).isOpen());
    CHECK(stack.front() == 1u);
    stack.toggle(0);
    CHECK(stack.front() == 0u);

    stack.closeFront();
    CHECK_FALSE(stack.at(0).isOpen());
    CHECK(stack.front() == 1u);
    CHECK(stack.under(both) == 1u);
}

//----------------------------------------------------------------
