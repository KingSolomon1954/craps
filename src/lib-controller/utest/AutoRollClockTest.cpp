//----------------------------------------------------------------
//
// File: AutoRollClockTest.cpp
//
//----------------------------------------------------------------

#include <controller/AutoRollClock.h>
#include <doctest/doctest.h>

using namespace Ctrl;
using Ms = AutoRollClock::Ms;

namespace {
const AutoRollClock::Clock::time_point t0{};
AutoRollClock::Clock::time_point at(long long ms) { return t0 + Ms(ms); }
}

//----------------------------------------------------------------

TEST_CASE("BuddyRollSettings: defaults and ranges")
{
    BuddyRollSettings s;
    CHECK(s.automation);
    CHECK(s.rollDelay == 10.0);
    CHECK(s.rollJitter == 3.0);
    CHECK(s.idleStop);
    CHECK(s.idleMinutes == 10.0);
    CHECK(s.problems().empty());

    s.rollDelay = 1.0;
    s.rollJitter = 61.0;
    s.idleMinutes = 500.0;
    CHECK_FALSE(s.problems().empty());
    s.fixRanges();
    CHECK(s.rollDelay == 10.0);
    CHECK(s.rollJitter == 3.0);
    CHECK(s.idleMinutes == 10.0);
    CHECK(s.problems().empty());

    s.rollDelay = 2.5;          // Fractions are fine
    s.rollJitter = 0.0;         // No jitter is fine
    CHECK(s.problems().empty());
}

//----------------------------------------------------------------

TEST_CASE("AutoRollClock: duration is delay plus jitter")
{
    BuddyRollSettings s;
    s.rollDelay = 5.0;
    s.rollJitter = 2.0;
    BuddyRng rng(5);
    for (int i = 0; i < 200; ++i)
    {
        const auto d = AutoRollClock::nextDuration(s, rng);
        CHECK(d >= Ms(5000));
        CHECK(d <= Ms(7000));
    }
    s.rollJitter = 0.0;
    CHECK(AutoRollClock::nextDuration(s, rng) == Ms(5000));
}

//----------------------------------------------------------------

TEST_CASE("AutoRollClock: counting down and due")
{
    AutoRollClock c;
    CHECK(c.state() == AutoRollClock::State::Idle);
    CHECK_FALSE(c.due(at(0)));

    c.start(at(0), Ms(10000), false);
    CHECK(c.state() == AutoRollClock::State::Counting);
    CHECK(c.remaining(at(4000)) == Ms(6000));
    CHECK_FALSE(c.due(at(9999)));
    CHECK(c.due(at(10000)));
    CHECK(c.remaining(at(12000)) == Ms(0));

    c.cancel();
    CHECK(c.state() == AutoRollClock::State::Idle);
    CHECK_FALSE(c.due(at(20000)));
}

//----------------------------------------------------------------

TEST_CASE("AutoRollClock: pause keeps the time left")
{
    AutoRollClock c;
    c.start(at(0), Ms(10000), false);
    c.pause(at(4000));
    CHECK(c.state() == AutoRollClock::State::Paused);
    CHECK(c.remaining(at(50000)) == Ms(6000));      // Held
    CHECK_FALSE(c.due(at(50000)));

    c.resume(at(50000));
    CHECK(c.state() == AutoRollClock::State::Counting);
    CHECK(c.remaining(at(50000)) == Ms(6000));
    CHECK(c.due(at(56000)));
}

//----------------------------------------------------------------

TEST_CASE("AutoRollClock: resume is never less than the floor")
{
    AutoRollClock c;
    c.start(at(0), Ms(10000), false);
    c.pause(at(9500));                              // 0.5 s left
    c.resume(at(30000));
    CHECK(c.remaining(at(30000)) == AutoRollClock::ResumeFloor);
    CHECK_FALSE(c.due(at(32999)));
    CHECK(c.due(at(33000)));
}

//----------------------------------------------------------------

TEST_CASE("AutoRollClock: started while paused")
{
    AutoRollClock c;
    c.start(at(0), Ms(8000), true);
    CHECK(c.state() == AutoRollClock::State::Paused);
    CHECK(c.remaining(at(99999)) == Ms(8000));
    c.resume(at(100000));
    CHECK(c.remaining(at(100000)) == Ms(8000));

    // Pause and resume with nothing counting do nothing
    AutoRollClock d;
    d.pause(at(0));
    d.resume(at(0));
    CHECK(d.state() == AutoRollClock::State::Idle);
}

//----------------------------------------------------------------

TEST_CASE("AutoRollClock: idle stop")
{
    BuddyRollSettings s;
    s.idleMinutes = 10.0;
    CHECK_FALSE(AutoRollClock::isIdle(s, at(0), at(599999)));
    CHECK(AutoRollClock::isIdle(s, at(0), at(600000)));
    s.idleStop = false;
    CHECK_FALSE(AutoRollClock::isIdle(s, at(0), at(99999999)));
}

//----------------------------------------------------------------
