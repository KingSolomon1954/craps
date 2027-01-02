//----------------------------------------------------------------
//
// File: RollCountdown.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/core/GameEvents.h>
#include <SFML/System/Clock.hpp>
#include <SFML/System/Time.hpp>

namespace Gui {

class RollCountdown
{
public:
    /// @name Modifiers
    /// @{
    void hear(const Ctrl::UslAutoRollTimer& news);
    /// @}

    /// @name Observers
    /// @{
    bool  isOn()     const { return isOn_; }
    bool  isPaused() const { return isPaused_; }
    float seconds()  const { return secondsAfter(since_.getElapsedTime().asSeconds()); }
    float secondsAfter(float heard) const;     ///< Left, that long after the last news
    float part() const;                        ///< Left of the whole wait, 1 to 0
    /// @}

private:
    bool      isOn_     = false;
    bool      isPaused_ = false;
    float     left_     = 0.0f;    ///< When the last news came
    float     whole_    = 0.0f;
    sf::Clock since_;
};

/*-----------------------------------------------------------*//**

@class RollCountdown

@brief How long until a buddy rolls by themselves.

The Controller has the timer that counts, and tells when it starts, pauses, goes on and
ends. This counts along in between, for the screen only.

*/

} // namespace Gui

//----------------------------------------------------------------
