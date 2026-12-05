//----------------------------------------------------------------
//
// File: AutoRollClock.cpp
//
//----------------------------------------------------------------

#include <controller/automation/AutoRollClock.h>
#include <algorithm>

using namespace Ctrl;

//----------------------------------------------------------------

AutoRollClock::Ms
AutoRollClock::nextDuration(const BuddyRollSettings& s, BuddyRng& rng)
{
    const double seconds = s.rollDelay + rng.between(0.0, s.rollJitter);
    return Ms(static_cast<long long>(seconds * 1000.0));
}

//----------------------------------------------------------------

void
AutoRollClock::start(Clock::time_point now, Ms duration, bool paused)
{
    left_     = duration;
    deadline_ = now + duration;
    state_    = paused ? State::Paused : State::Counting;
}

//----------------------------------------------------------------

void
AutoRollClock::pause(Clock::time_point now)
{
    if (state_ != State::Counting) return;
    left_  = remaining(now);
    state_ = State::Paused;
}

//----------------------------------------------------------------

void
AutoRollClock::resume(Clock::time_point now)
{
    if (state_ != State::Paused) return;
    left_     = std::max(left_, ResumeFloor);
    deadline_ = now + left_;
    state_    = State::Counting;
}

//----------------------------------------------------------------

void
AutoRollClock::cancel()
{
    state_ = State::Idle;
    left_  = Ms{0};
}

//----------------------------------------------------------------

AutoRollClock::Ms
AutoRollClock::remaining(Clock::time_point now) const
{
    switch (state_)
    {
    case State::Counting:
        return std::max(Ms{0},
            std::chrono::duration_cast<Ms>(deadline_ - now));
    case State::Paused:
        return left_;
    case State::Idle:
        break;
    }
    return Ms{0};
}

//----------------------------------------------------------------

bool
AutoRollClock::due(Clock::time_point now) const
{
    return state_ == State::Counting && now >= deadline_;
}

//----------------------------------------------------------------

bool
AutoRollClock::isIdle(const BuddyRollSettings& s,
                      Clock::time_point lastInput, Clock::time_point now)
{
    if (!s.idleStop) return false;
    return now - lastInput >=
        std::chrono::duration_cast<Clock::duration>(
            std::chrono::duration<double, std::ratio<60>>(s.idleMinutes));
}

//----------------------------------------------------------------
