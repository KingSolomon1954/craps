//----------------------------------------------------------------
//
// File: EntryWindowTest.cpp
//
//----------------------------------------------------------------

#include <gui/table/TableLayout.h>
#include <gui/windows/EntryWindow.h>
#include <doctest/doctest.h>

using Gui::EntryWindow;
using Answer = Gui::EntryWindow::Answer;

//----------------------------------------------------------------

TEST_CASE("EntryWindow:the first character replaces what was there")
{
    EntryWindow window;
    window.open({.title = "Place 6", .lines = {}, .text = "24", .longest = 3,
                 .digitsOnly = true});
    CHECK(window.text() == "24");
    CHECK(window.key(EntryWindow::enter) == Answer::Done);
    for (char32_t c : U"x1-2\r34") window.type(c);       // Digits, at most three
    CHECK(window.text() == "123");
    CHECK(window.key(EntryWindow::backspace) == Answer::None);
    CHECK(window.text() == "12");

    window.open({.title = "", .lines = {}, .text = "24"});
    (void) window.key(EntryWindow::backspace);
    CHECK(window.text().empty());
    (void) window.key(EntryWindow::backspace);
    window.type(U'a');
    window.type(U' ');
    window.type(U'\u00e9');                              // Not plain ASCII
    CHECK(window.text() == "a ");
    CHECK(window.key(EntryWindow::escape) == Answer::Cancelled);
}

//----------------------------------------------------------------

TEST_CASE("EntryWindow:a refusal goes away with the next key")
{
    EntryWindow window;
    window.open({});
    window.refuse("No");
    CHECK(window.whyNot() == "No");
    window.type(U'1');
    CHECK(window.whyNot().empty());
}

//----------------------------------------------------------------

TEST_CASE("EntryWindow:its buttons are inside it, and it stays on the screen")
{
    EntryWindow window;
    window.open({.title = "Place 6", .lines = {"One", "Two"}});
    for (sf::Vector2f corner : {sf::Vector2f{}, sf::Vector2f{1900.0f, 1070.0f}})
    {
        const sf::FloatRect all = window.area(corner);
        CHECK(all.position.x + all.size.x <= Gui::TableLayout::screen.x);
        CHECK(all.position.y + all.size.y <= Gui::TableLayout::screen.y);
        const sf::FloatRect ok     = window.okButton(corner);
        const sf::FloatRect cancel = window.cancelButton(corner);
        CHECK(all.findIntersection(ok)     == ok);
        CHECK(all.findIntersection(cancel) == cancel);
        CHECK_FALSE(ok.findIntersection(cancel));
        CHECK(window.press(corner, ok.getCenter())     == Answer::Done);
        CHECK(window.press(corner, cancel.getCenter()) == Answer::Cancelled);
        CHECK(window.press(corner, all.position)       == Answer::None);
    }
}

//----------------------------------------------------------------
