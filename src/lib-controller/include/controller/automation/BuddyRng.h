//----------------------------------------------------------------
//
// File: BuddyRng.h
//
//----------------------------------------------------------------

#pragma once

#include <cstdint>
#include <random>

namespace Ctrl {

/// @brief Random numbers for buddy decisions and roll timing.
///    
/// Random numbers for buddy decisions and roll timing. Kept apart from
/// the dice so that buddy behavior never touches the rolls, and seedable
/// so that tests are repeatable.
class BuddyRng
{
public:
    explicit BuddyRng(std::uint64_t seed = std::random_device{}()) : eng_(seed) {}

    /// Uniform in [0, 100)
    double percent() { return std::uniform_real_distribution<double>(0.0, 100.0)(eng_); }

    /// True with the given percent chance. 0 never, 100 always, and
    /// neither uses up a random number.
    bool chance(double pct)
    {
        if (pct <= 0.0)   return false;
        if (pct >= 100.0) return true;
        return percent() < pct;
    }

    /// Uniform in [lo, hi]; lo if hi <= lo
    double between(double lo, double hi)
    {
        if (hi <= lo) return lo;
        return std::uniform_real_distribution<double>(lo, hi)(eng_);
    }

private:
    std::mt19937_64 eng_;
};

} // namespace Ctrl

//----------------------------------------------------------------
