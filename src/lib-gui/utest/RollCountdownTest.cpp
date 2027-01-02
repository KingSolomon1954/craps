//----------------------------------------------------------------
//
// File: RollCountdownTest.cpp
//
//----------------------------------------------------------------

#include <gui/model/RollCountdown.h>
#include <gui/table/BetMaker.h>
#include <gui/table/RollButton.h>
#include <doctest/doctest.h>

using Gui::BetMaker;
using Gui::RollCountdown;
using Gui::ShownTable;
using State = Ctrl::UslAutoRollTimer::What;
using What  = Gui::TableAction::What;

namespace {

Ctrl::UslAutoRollTimer
news(State what, int left)
{
    Ctrl::UslAutoRollTimer usl;
    usl.what        = what;
    usl.remainingMs = left;
    return usl;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("RollCountdown:counts along with the Controller")
{
    RollCountdown count;
    CHECK_FALSE(count.isOn());
    CHECK(count.part() == 0.0f);

    count.hear(news(State::Started, 10000));
    CHECK(count.isOn());
    CHECK(count.secondsAfter(4.0f)  == doctest::Approx(6.0f));
    CHECK(count.secondsAfter(11.0f) == 0.0f);

    count.hear(news(State::Paused, 2000));
    CHECK(count.isPaused());
    CHECK(count.secondsAfter(60.0f) == doctest::Approx(2.0f));
    CHECK(count.part() == doctest::Approx(0.2f));

    count.hear(news(State::Resumed, 3000));                  // The least it goes on with
    CHECK_FALSE(count.isPaused());
    CHECK(count.part() == doctest::Approx(0.3f).epsilon(0.02));

    count.hear(news(State::Cancelled, 0));
    CHECK_FALSE(count.isOn());
    count.hear(news(State::Paused, 5000));                   // Paused from its start
    CHECK(count.part() == doctest::Approx(1.0f));
}

//----------------------------------------------------------------

TEST_CASE("RollCountdown:the buttons")
{
    BetMaker   maker(Gui::TableStyle::royalBlue());
    ShownTable table;
    table.seated = {{"B-1", "Arthur", "", true}};
    const sf::Vector2f pause = Gui::pauseButton().getCenter();
    const sf::Vector2f dice  = Gui::rollButton().getCenter();
    CHECK(maker.press(table, pause).what == What::Nothing);  // It is not there

    table.buddyRolls.automation = true;
    const Gui::TableAction held = maker.press(table, pause);
    CHECK(held.what == What::PauseBuddyRolls);
    CHECK(held.pause);
    (void) maker.key(table, 'g');
    const Gui::TableAction on = maker.key(table, 'u');       // The menu does the same
    CHECK(on.what == What::PauseBuddyRolls);
    CHECK_FALSE(on.pause);

    CHECK(maker.key(table, 'u').pause);                      // And so does the key
    CHECK_FALSE(maker.key(table, 'u').pause);
    ShownTable alone = table;
    alone.seated.clear();
    CHECK(maker.key(alone, 'u').what == What::Nothing);
    CHECK(maker.notice());                                   // It says why

    maker.hear(news(State::Started, 50));
    CHECK(maker.press(table, dice).what == What::Nothing);   // Arthur is rolling already
    maker.hear(news(State::Started, 9000));
    CHECK(maker.press(table, dice).what == What::Roll);      // At once
}

//----------------------------------------------------------------
