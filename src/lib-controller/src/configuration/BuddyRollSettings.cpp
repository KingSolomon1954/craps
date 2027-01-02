//----------------------------------------------------------------
//
// File: BuddyRollSettings.cpp
//
//----------------------------------------------------------------

#include <controller/configuration/BuddyRollSettings.h>
#include <exception>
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

std::map<std::string, std::string>
BuddyRollSettings::words() const
{
    auto text = [](double v)
    {
        std::string t = std::to_string(v);
        while (t.size() > 1 && t.back() == '0') t.pop_back();
        if (t.back() == '.') t.push_back('0');
        return t;
    };
    return {{"automation",  automation ? "true" : "false"},
            {"rollDelay",   text(rollDelay)},
            {"rollJitter",  text(rollJitter)},
            {"idleStop",    idleStop ? "true" : "false"},
            {"idleMinutes", text(idleMinutes)}};
}

//----------------------------------------------------------------

bool
BuddyRollSettings::isUsable(const std::string& name, const std::string& text)
{
    if (name == "automation" || name == "idleStop")
    {
        return text == "true" || text == "false";
    }
    double value = 0.0;
    try
    {
        size_t used = 0;
        value = std::stod(text, &used);
        if (used != text.size()) return false;
    }
    catch (const std::exception&)
    {
        return false;
    }
    BuddyRollSettings s;
    if      (name == "rollDelay")   s.rollDelay   = value;
    else if (name == "rollJitter")  s.rollJitter  = value;
    else if (name == "idleMinutes") s.idleMinutes = value;
    else return false;
    return s.problems().empty();
}

//----------------------------------------------------------------
