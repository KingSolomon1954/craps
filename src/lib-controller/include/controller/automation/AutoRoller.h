//----------------------------------------------------------------
//
// File: AutoRoller.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/automation/AutoRollClock.h>
#include <controller/automation/BuddyRng.h>
#include <controller/core/GameEvents.h>
#include <gen/TimerManager.h>

namespace Ctrl {

class AutoRoller
{
public:
    AutoRoller();
   ~AutoRoller();

    /// @name Events, all on the event thread
    /// @{
    void onReadyForRoll();                  ///< Dice landed or game started
    void onPaused(PauseKind kind, bool paused);
    void onUserActive();                    ///< A key was pressed
    void onRollStarting();                  ///< Any roll, by hand or auto
    void onSettingsChanged();               ///< Buddy roll settings edited
    /// @}

    /// True if the countdown has run out and a roll is due
    bool isDue() const;

private:
    void maybeArm();
    void cancelCount();
    void publish(UslAutoRollTimer::What what, AutoRollClock::Ms left) const;
    bool paused() const { return surfacePaused_ || userPaused_; }
    static bool shooterIsBuddy();

    AutoRollClock             clock_;
    BuddyRng                  rng_;
    Gen::TimerManager::TimerId timerId_ = -1;
    bool                      ready_          = false;
    bool                      surfacePaused_  = false;
    bool                      userPaused_     = false;
    bool                      idleStopped_    = false;
    AutoRollClock::Clock::time_point lastInput_ = AutoRollClock::Clock::now();
};

/*-----------------------------------------------------------*//**

@class AutoRoller

@brief Rolls the dice for a buddy shooter after a delay

The View says when the dice have landed (ReqReadyForRoll). If the shooter
is a buddy and automatic rolling is on, a countdown of the configured
delay plus a random jitter begins and UslAutoRollTimer tells the View, which
counts down by itself. When the timer runs out it sends ReqAutoRollDue to
the event thread, which then rolls like a ReqRollDice. A person rolling
first, or the shooter changing, cancels the count.

A pause holds the count. There are two kinds, from the View: something
other than the betting menu is open, and the person's own Pause. The count
goes on when neither is left.

When nobody has pressed a key for the idle limit, no count is started and
a message says so. The next key press starts it.

The settings are read from the config at the start of each count.

*/

} // namespace Ctrl

//----------------------------------------------------------------
