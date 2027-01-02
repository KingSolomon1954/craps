//----------------------------------------------------------------
//
// File: BuddyRollSettings.h
//
//----------------------------------------------------------------

#pragma once

#include <map>
#include <string>

namespace Ctrl {

/// @brief How buddies roll the dice for themselves
//
/// From config.yaml, section
/// ". Out-of-range values are replaced by the default.
struct BuddyRollSettings
{
    bool   automation  = false;   ///< Buddy shooters roll by themselves. Off
                                  ///< by default: the person rolls for them
    double rollDelay   = 10.0;    ///< Seconds from the dice landing
    double rollJitter  = 3.0;     ///< Up to this many more, at random
    bool   idleStop    = true;    ///< Stop rolling when nobody is there
    double idleMinutes = 10.0;    ///< Minutes without input before that

    static constexpr double MinDelay  = 2.0,  MaxDelay  = 120.0;
    static constexpr double MinJitter = 0.0,  MaxJitter = 60.0;
    static constexpr double MinIdle   = 1.0,  MaxIdle   = 240.0;

    /// Which of the values are out of range, as sentences, one per value.
    /// Leaves the values as they are.
    std::string problems() const;

    /// The values by their names in config.yaml, without "buddies."
    std::map<std::string, std::string> words() const;

    /// True when a value with that name can be this text
    static bool isUsable(const std::string& name, const std::string& text);

    /// Replaces each out-of-range value by its default
    void fixRanges();
};

} // namespace Ctrl

//----------------------------------------------------------------
