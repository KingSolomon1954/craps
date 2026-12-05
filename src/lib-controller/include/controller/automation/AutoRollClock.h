//----------------------------------------------------------------
//
// File: AutoRollClock.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/automation/BuddyRng.h>
#include <controller/configuration/BuddyRollSettings.h>
#include <chrono>
#include <string>

namespace Ctrl {

/// The time rules of an automatic roll as a little state machine. It holds
/// no timer: the caller says what time it is. That keeps it testable.
class AutoRollClock
{
public:
    using Clock = std::chrono::steady_clock;
    using Ms    = std::chrono::milliseconds;

    /// The least time left when a paused count resumes
    static constexpr Ms ResumeFloor{3000};

    enum class State { Idle, Counting, Paused };

    State state() const { return state_; }

    /// Seconds to count for a new roll: the delay plus a random part of
    /// the jitter, drawn afresh each time
    static Ms nextDuration(const BuddyRollSettings& s, BuddyRng& rng);

    /// Starts counting. If paused is true, the count is held.
    void start(Clock::time_point now, Ms duration, bool paused);
    void pause(Clock::time_point now);
    /// Continues with the time left, but at least ResumeFloor
    void resume(Clock::time_point now);
    void cancel();

    /// Time left. While paused, what was left at the pause.
    Ms remaining(Clock::time_point now) const;

    /// A count has run out
    bool due(Clock::time_point now) const;

    /// True when the last input is older than the idle limit
    static bool isIdle(const BuddyRollSettings& s,
                       Clock::time_point lastInput, Clock::time_point now);

private:
    State           state_ = State::Idle;
    Clock::time_point deadline_{};
    Ms              left_{0};
};

/*-----------------------------------------------------------*//**

@class AutoRollClock

@brief The timing rules for a buddy shooter's roll

Counting starts when the dice have landed. A pause, whatever its reason,
holds the count and keeps what was left. Resuming gives back what was
left, or ResumeFloor if that is less, so that the dice never go the
instant a menu closes. Nothing here touches a timer or the game.

*/

} // namespace Ctrl

//----------------------------------------------------------------
