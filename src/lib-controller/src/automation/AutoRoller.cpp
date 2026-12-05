//----------------------------------------------------------------
//
// File: AutoRoller.cpp
//
//----------------------------------------------------------------

#include <controller/automation/AutoRoller.h>
#include <controller/configuration/ConfigManager.h>
#include <controller/core/Globals.h>
#include <controller/core/PlayerManager.h>
#include <craps/CrapsTable.h>
#include <craps/Player.h>
#include <gen/EventManager.h>
#include <gen/Logger.h>

using namespace Ctrl;
using Clock = AutoRollClock::Clock;

//----------------------------------------------------------------

AutoRoller::AutoRoller()
{
    // The timer thread only sends an event; the event thread does the rest
    timerId_ = Gen::TimerManager::instance().createTimer(
        []
        {
            Gen::EventManager::instance().publish(Ctrl::ReqAutoRollDue{});
        });
}

//----------------------------------------------------------------

AutoRoller::~AutoRoller()
{
    Gen::TimerManager::instance().cancelTimer(timerId_);
}

//----------------------------------------------------------------

bool
AutoRoller::shooterIsBuddy()
{
    if (Gbl::pTable == nullptr || Gbl::pPlayerMgr == nullptr) return false;
    const Craps::Player* shooter = Gbl::pTable->getCurrentShooter();
    return shooter != nullptr && shooter != Gbl::pPlayerMgr->getUserPlayer();
}

//----------------------------------------------------------------

void
AutoRoller::publish(UslAutoRollTimer::What what, AutoRollClock::Ms left) const
{
    UslAutoRollTimer ev;
    ev.what        = what;
    ev.remainingMs = static_cast<int>(left.count());
    Gen::EventManager::instance().publish(ev);
}

//----------------------------------------------------------------

void
AutoRoller::cancelCount()
{
    Gen::TimerManager::instance().cancelTimer(timerId_);
    if (clock_.state() != AutoRollClock::State::Idle)
    {
        clock_.cancel();
        publish(UslAutoRollTimer::What::Cancelled, AutoRollClock::Ms{0});
    }
}

//----------------------------------------------------------------

void
AutoRoller::maybeArm()
{
    if (!ready_ || clock_.state() != AutoRollClock::State::Idle ||
        Gbl::pConfigMgr == nullptr || !shooterIsBuddy())
    {
        return;
    }
    const BuddyRollSettings s = Gbl::pConfigMgr->buddyRollSettings();
    if (!s.automation)
    {
        return;
    }

    const auto now = Clock::now();
    if (AutoRollClock::isIdle(s, lastInput_, now))
    {
        if (!idleStopped_)
        {
            idleStopped_ = true;
            Ctrl::UslGameMessage usl;
            usl.message = GameMessage(MessageCategory::Feedback)
                .plain("Buddy rolls are waiting: no input for " +
                       std::to_string(static_cast<int>(s.idleMinutes)) +
                       " minutes, press any key to go on");
            Gen::EventManager::instance().publish(usl);
        }
        return;
    }

    const auto length = AutoRollClock::nextDuration(s, rng_);
    clock_.start(now, length, paused());
    if (paused())
    {
        publish(UslAutoRollTimer::What::Paused, length);
    }
    else
    {
        publish(UslAutoRollTimer::What::Started, length);
        Gen::TimerManager::instance().armTimer(timerId_, length);
    }
}

//----------------------------------------------------------------

void
AutoRoller::onReadyForRoll()
{
    ready_ = true;
    maybeArm();
}

//----------------------------------------------------------------

//
// A count under way was made from the old settings. Throw it away and, if
// the dice are at rest, start one from the new.
//
void
AutoRoller::onSettingsChanged()
{
    cancelCount();
    idleStopped_ = false;
    maybeArm();
}

//----------------------------------------------------------------

void
AutoRoller::onRollStarting()
{
    ready_ = false;
    cancelCount();
}

//----------------------------------------------------------------

void
AutoRoller::onPaused(PauseKind kind, bool isPaused)
{
    const bool was = paused();
    (kind == PauseKind::User ? userPaused_ : surfacePaused_) = isPaused;
    if (paused() == was)
    {
        return;
    }

    const auto now = Clock::now();
    if (paused() && clock_.state() == AutoRollClock::State::Counting)
    {
        clock_.pause(now);
        Gen::TimerManager::instance().cancelTimer(timerId_);
        publish(UslAutoRollTimer::What::Paused, clock_.remaining(now));
    }
    else if (!paused() && clock_.state() == AutoRollClock::State::Paused)
    {
        clock_.resume(now);
        const auto left = clock_.remaining(now);
        publish(UslAutoRollTimer::What::Resumed, left);
        Gen::TimerManager::instance().armTimer(timerId_, left);
    }
}

//----------------------------------------------------------------

void
AutoRoller::onUserActive()
{
    lastInput_ = Clock::now();
    if (idleStopped_)
    {
        idleStopped_ = false;
        maybeArm();
    }
}

//----------------------------------------------------------------

bool
AutoRoller::isDue() const
{
    return clock_.due(Clock::now());
}

//----------------------------------------------------------------
