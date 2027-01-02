//----------------------------------------------------------------
//
// File: DiceShow.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/animation/DiceThrow.h>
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
    bool hold(const ShownTable& shown, ShownTable& newer);   ///< True when it took the newer one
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
    float seconds() const;                        ///< Into the throw, at the Slow speed
    bool  landed() const;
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
    std::optional<ShownTable> held_;       ///< While the dice are in the air
    Result                    result_;
    std::string               title_;
    float                     slower_  = 0.5f;   ///< Times the length of the throw
    float                     stay_    = usualStay;
    bool                      skipped_ = false;
    sf::Clock                 clock_;      ///< From the start, and then from the landing

    void start(const ShownTable& shown, const ShownTable& newer);
};

/*-----------------------------------------------------------*//**

@class DiceShow

@brief Keeps the result of a roll back until the dice have landed.

The engine is done with a roll before the dice are seen to move. So a copy of the table that
has a new roll is held here, and with it all later ones, until the throw is over. Everything
on the screen is drawn from the shown table, so nothing can tell the result early.

@li With the animation speed Off nothing is held, and there is no throw.
@li Going to another table is not a roll.
@li After the dice land they stay in sight for stay() seconds, whatever the animation speed,
    because reading takes as long after a fast throw. That holds nothing up.

*/

} // namespace Gui

//----------------------------------------------------------------
