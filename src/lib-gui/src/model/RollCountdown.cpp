//----------------------------------------------------------------
//
// File: RollCountdown.cpp
//
//----------------------------------------------------------------

#include <gui/model/RollCountdown.h>
#include <algorithm>

using namespace Gui;

//----------------------------------------------------------------

void
RollCountdown::hear(const Ctrl::UslAutoRollTimer& news)
{
    using What = Ctrl::UslAutoRollTimer::What;
    const bool before = isOn_;
    isOn_     = news.what != What::Cancelled;
    isPaused_ = news.what == What::Paused;
    left_     = static_cast<float>(news.remainingMs) / 1000.0f;
    const bool isNew = !before || news.what == What::Started;
    whole_    = isNew ? left_ : std::max(whole_, left_);    // It can go on with a little more
    since_.restart();
}

//----------------------------------------------------------------

float
RollCountdown::secondsAfter(float heard) const
{
    if (!isOn_)    return 0.0f;
    if (isPaused_) return left_;
    return std::max(0.0f, left_ - heard);
}

//----------------------------------------------------------------

float
RollCountdown::part() const
{
    return whole_ > 0.0f ? std::clamp(seconds() / whole_, 0.0f, 1.0f) : 0.0f;
}

//----------------------------------------------------------------
