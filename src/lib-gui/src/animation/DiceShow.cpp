//----------------------------------------------------------------
//
// File: DiceShow.cpp
//
//----------------------------------------------------------------

#include <gui/animation/DiceShow.h>
#include <SFML/System/Time.hpp>
#include <algorithm>
#include <utility>

using namespace Gui;
using Ctrl::AnimationSpeed;

//----------------------------------------------------------------

bool
DiceShow::hold(const ShownTable& shown, ShownTable& newer)
{
    if (!inAir())
    {
        const bool rolled = newer.name == shown.name && newer.rolls > shown.rolls &&
                            !newer.history.empty();
        if (!rolled || newer.animationSpeed == AnimationSpeed::Off) return false;
        start(shown, newer);
    }
    held_ = std::move(newer);
    return true;
}

//----------------------------------------------------------------

void
DiceShow::start(const ShownTable& shown, const ShownTable& newer)
{
    std::size_t seat = ShownTable::userSeat;
    std::string who  = "The shooter";
    for (std::size_t i = 0; i < shown.seats.size(); ++i)
    {
        if (!shown.seats[i] || !shown.seats[i]->isShooter) continue;
        seat = i;
        who  = shown.seats[i]->name;
    }
    const ShownRoll& roll = newer.history.front();
    result_  = resultOf(roll, shown.point == 0);
    title_   = who + " is rolling  ·  " +
               (shown.point == 0 ? "Come Out" : "Point " + std::to_string(shown.point));
    slower_  = newer.animationSpeed == AnimationSpeed::Fast ? 0.3f :
               newer.animationSpeed == AnimationSpeed::Slow ? 1.0f : 0.5f;
    skipped_ = false;
    throw_.emplace(DiceThrow::styleOf(seat), seat, std::array{roll.die1, roll.die2},
                   newer.rolls);
    clock_.restart();
}

//----------------------------------------------------------------

DiceShow::Result
DiceShow::resultOf(const ShownRoll& roll, bool comeOut)
{
    using What = ShownRoll::What;
    const unsigned    total = roll.die1 + roll.die2;
    const std::string words = std::to_string(total);
    if (roll.what == What::SevenOut) return {"Seven Out", Result::Tone::Bad};
    if (roll.what == What::Point)    return {"Point " + words, Result::Tone::Point};
    if (roll.what == What::Winner || (comeOut && (total == 7 || total == 11)))
    {
        return {words + ", Winner", Result::Tone::Good};
    }
    if (comeOut && (total <= 3 || total == 12)) return {words + ", Craps", Result::Tone::Bad};
    return {words, Result::Tone::Plain};
}

//----------------------------------------------------------------

float
DiceShow::seconds() const
{
    if (!throw_) return 0.0f;
    if (!inAir() || skipped_) return throw_->length();
    return std::min(throw_->length(), clock_.getElapsedTime().asSeconds() / slower_);
}

//----------------------------------------------------------------

bool
DiceShow::landed() const
{
    return throw_ && seconds() >= throw_->length();
}

//----------------------------------------------------------------

void
DiceShow::skip()
{
    if (inAir()) skipped_ = true;
}

//----------------------------------------------------------------

std::optional<ShownTable>
DiceShow::takeLanded()
{
    if (!inAir() || !landed()) return std::nullopt;
    clock_.restart();
    return std::exchange(held_, std::nullopt);
}

//----------------------------------------------------------------

void
DiceShow::setStay(float seconds)
{
    stay_ = std::clamp(seconds, leastStay, mostStay);
}

//----------------------------------------------------------------
