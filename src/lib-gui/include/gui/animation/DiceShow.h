//----------------------------------------------------------------
//
// File: DiceShow.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/animation/DiceThrow.h>
#include <gui/animation/HandMotion.h>
#include <gui/animation/PlayerHands.h>
#include <gui/model/ShownTable.h>
#include <SFML/System/Clock.hpp>
#include <SFML/System/Time.hpp>
#include <optional>
#include <string>

namespace Gui {

class DiceShow
{
public:
    static constexpr float usualStay = 2.0f;      ///< In seconds
    static constexpr float leastStay = 0.5f;
    static constexpr float mostStay  = 30.0f;

    /// @name Modifiers
    /// @{
    void setStay(float seconds);                  ///< How long the dice are seen after landing
    bool hold(const ShownTable& shown, ShownTable& newer,
              const PlayerHands& hands);          ///< True when it took the newer one
    void skip();                                  ///< The dice land at once
    std::optional<ShownTable> takeLanded();       ///< The newest copy, once, when they lie still
    /// @}

    /// @name Observers
    /// @{
    bool inAir() const { return held_.has_value(); }
    float stay() const { return stay_; }
    bool isOver() const { return isOverAfter(clock_.getElapsedTime().asSeconds()); }
    bool isOverAfter(float seconds) const { return !inAir() && seconds > stay_; }   ///< Landing
    const std::optional<DiceThrow>& current() const { return throw_; }
    bool  landed() const { return landedAfter(clock_.getElapsedTime().asSeconds()); }
    struct Picture                                ///< What is seen
    {
        std::array<DiePose, 2>   dice;
        std::optional<HandShape> hand;            ///< Nothing when it is gone
        bool                     held = false;    ///< The dice are in it
        SkinTone                 skin = SkinTone::Medium;
        std::size_t              seat = 0;        ///< Of the shooter
    };
    Picture picture() const { return pictureAt(started_.getElapsedTime().asSeconds()); }
    Picture pictureAt(float seconds) const;       ///< After the start. Only with a current().
    bool    landedAfter(float seconds) const;     ///< The same
    const std::string& title() const { return title_; }
    struct Result
    {
        enum class Tone { Plain, Point, Good, Bad };
        std::string words;
        Tone        tone = Tone::Plain;       ///< As the Pass Line sees it
    };
    const Result& result() const { return result_; }

    static Result resultOf(const ShownRoll& roll, bool comeOut);
    /// @}

private:
    std::optional<DiceThrow>  throw_;
    std::optional<HandMotion> motion_;
    HandLook                  look_;
    std::size_t               seat_ = 0;
    std::optional<ShownTable> held_;       ///< While the dice are in the air
    Result                    result_;
    std::string               title_;
    float                     slower_  = 0.5f;   ///< Times the length of the throw
    float                     handSlower_ = 1.0f;   ///< The same for the hand
    float                     stay_    = usualStay;
    bool                      skipped_ = false;
    sf::Clock                 clock_;      ///< From the start, and then from the landing
    sf::Clock                 started_;    ///< The hand goes away after the landing too

    float throwSeconds(float seconds) const;   ///< Into the throw, below 0 while it is held
    void start(const ShownTable& shown, const ShownTable& newer, const PlayerHands& hands);
};

/*-----------------------------------------------------------*//**

@class DiceShow

@brief Keeps the result of a roll back until the dice have landed.

The engine is done with a roll before the dice are seen to move. So a copy of the table that
has a new roll is held here, and with it all later ones, until the throw is over. Everything
on the screen is drawn from the shown table, so nothing can tell the result early.

@li With the animation speed Off nothing is held, and there is no throw.
@li The shooter's hand gets the dice ready and throws them, in the shooter's own style. The
    dice turn with the hand so that they fly on from there without a jump.
@li Going to another table is not a roll.
@li After the dice land they stay in sight for stay() seconds, whatever the animation speed,
    because reading takes as long after a fast throw. That holds nothing up.

*/

} // namespace Gui

//----------------------------------------------------------------
