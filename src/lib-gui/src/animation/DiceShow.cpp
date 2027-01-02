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
DiceShow::hold(const ShownTable& shown, ShownTable& newer, const PlayerHands& hands)
{
    if (!inAir())
    {
        const bool rolled = newer.name == shown.name && newer.rolls > shown.rolls &&
                            !newer.history.empty();
        if (!rolled || newer.animationSpeed == AnimationSpeed::Off) return false;
        start(shown, newer, hands);
    }
    held_ = std::move(newer);
    return true;
}

//----------------------------------------------------------------

void
DiceShow::start(const ShownTable& shown, const ShownTable& newer, const PlayerHands& hands)
{
    std::string id;
    seat_ = ShownTable::userSeat;
    std::string who  = "The shooter";
    for (std::size_t i = 0; i < shown.seats.size(); ++i)
    {
        if (!shown.seats[i] || !shown.seats[i]->isShooter) continue;
        seat_ = i;
        id   = shown.seats[i]->id;
        who  = shown.seats[i]->name;
    }
    const ShownRoll& roll = newer.history.front();
    result_  = resultOf(roll, shown.point == 0);
    title_   = who + " is rolling  ·  " +
               (shown.point == 0 ? "Come Out" : "Point " + std::to_string(shown.point));
    switch (newer.animationSpeed)
    {
        case AnimationSpeed::Fast: slower_ = 0.3f; handSlower_ = 0.6f; break;
        case AnimationSpeed::Slow: slower_ = 1.0f; handSlower_ = 1.4f; break;
        default:                   slower_ = 0.5f; handSlower_ = 1.0f; break;
    }
    skipped_ = false;
    look_    = hands.lookOf(id);
    motion_.emplace(look_.style, seat_);
    throw_.emplace(look_.style, motion_->diceAt(motion_->release()),
                   std::array{roll.die1, roll.die2}, newer.rolls);
    started_.restart();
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
DiceShow::throwSeconds(float seconds) const
{
    if (!inAir() || skipped_) return throw_->length();
    return std::min(throw_->length(), (seconds - motion_->release() * handSlower_) / slower_);
}

//----------------------------------------------------------------

bool
DiceShow::landedAfter(float seconds) const
{
    return throw_ && throwSeconds(seconds) >= throw_->length();
}

//----------------------------------------------------------------

DiceShow::Picture
DiceShow::pictureAt(float seconds) const
{
    const float into = throwSeconds(seconds);
    Picture picture{.dice = throw_->at(into), .hand = {}, .held = into < 0.0f,
                    .skin = look_.skin, .seat = seat_};
    const float hand = seconds / handSlower_;
    if (!skipped_ && hand < motion_->length()) picture.hand = motion_->at(hand);
    if (picture.held)
    {
        const auto places = motion_->diceAt(hand);
        const Turn since  = picture.hand->turn * motion_->at(motion_->release()).turn.back();
        for (std::size_t i = 0; i < places.size(); ++i)
        {
            picture.dice[i] = {places[i], since * picture.dice[i].turn};
        }
    }
    return picture;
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
