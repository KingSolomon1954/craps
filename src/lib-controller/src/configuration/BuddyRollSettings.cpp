//----------------------------------------------------------------
//
// File: BuddyRollSettings.cpp
//
//----------------------------------------------------------------

#include <controller/configuration/BuddyRollSettings.h>
#include <sstream>

using namespace Ctrl;

namespace {

BuddyRollSettings defaults;     // The default values live in the struct

void
check(std::ostringstream& os, const char* name, double v, double lo, double hi)
{
    if (!(v >= lo && v <= hi))      // Also catches NaN
    {
        os << "buddies." << name << " " << v << " is not from " << lo
           << " to " << hi << ". ";
    }
}

} // namespace

//----------------------------------------------------------------

std::string
BuddyRollSettings::problems() const
{
    std::ostringstream os;
    check(os, "rollDelay",   rollDelay,   MinDelay,  MaxDelay);
    check(os, "rollJitter",  rollJitter,  MinJitter, MaxJitter);
    check(os, "idleMinutes", idleMinutes, MinIdle,   MaxIdle);
    return os.str();
}

//----------------------------------------------------------------

void
BuddyRollSettings::fixRanges()
{
    if (!(rollDelay >= MinDelay && rollDelay <= MaxDelay))
        rollDelay = defaults.rollDelay;
    if (!(rollJitter >= MinJitter && rollJitter <= MaxJitter))
        rollJitter = defaults.rollJitter;
    if (!(idleMinutes >= MinIdle && idleMinutes <= MaxIdle))
        idleMinutes = defaults.idleMinutes;
}
