//----------------------------------------------------------------
//
// File: ProgressiveKind.cpp
//
//----------------------------------------------------------------

#include <craps/ProgressiveKind.h>
#include <craps/CrapsTypes.h>

using namespace Craps;

namespace {

struct Names
{
    ProgressiveKind kind;
    const char*     code;
    const char*     display;
};

constexpr Names names[] =
{
    { ProgressiveKind::PassLineRun,    "PassLineRun",    "PassLine Run"    },
    { ProgressiveKind::DontPassRun,    "DontPassRun",    "DontPass Run"    },
    { ProgressiveKind::NaturalRun,     "NaturalRun",     "Natural Run"     },
    { ProgressiveKind::CrapsRun,       "CrapsRun",       "Craps Run"       },
    { ProgressiveKind::FieldRun,       "FieldRun",       "Field Run"       },
    { ProgressiveKind::DontFieldRun,   "DontFieldRun",   "DontField Run"   },
    { ProgressiveKind::PlaceRun,       "PlaceRun",       "Place Run"       },
    { ProgressiveKind::DontPlaceRun,   "DontPlaceRun",   "DontPlace Run"   },
    { ProgressiveKind::HardwayRun,     "HardwayRun",     "Hardway Run"     },
    { ProgressiveKind::EasywayRun,     "EasywayRun",     "Easyway Run"     },
    { ProgressiveKind::PointRatchet,   "PointRatchet",   "Point Ratchet"   },
    { ProgressiveKind::EdgeRatchet,    "EdgeRatchet",    "Edge Ratchet"    },
    { ProgressiveKind::RainbowRatchet, "RainbowRatchet", "Rainbow Ratchet" },
};

} // namespace

//----------------------------------------------------------------

std::string
EnumProgressiveKind::toString(ProgressiveKind k) noexcept
{
    for (const auto& n : names)
        if (n.kind == k) return n.code;
    return "Invalid";
}

//----------------------------------------------------------------

std::string
EnumProgressiveKind::displayName(ProgressiveKind k) noexcept
{
    for (const auto& n : names)
        if (n.kind == k) return n.display;
    return "Invalid";
}

//----------------------------------------------------------------

ProgressiveKind
EnumProgressiveKind::fromString(const std::string& s) noexcept
{
    for (const auto& n : names)
        if (s == n.code) return n.kind;
    return ProgressiveKind::Invalid;
}

//----------------------------------------------------------------

bool
EnumProgressiveKind::isRatchet(ProgressiveKind k) noexcept
{
    return k == ProgressiveKind::PointRatchet ||
           k == ProgressiveKind::EdgeRatchet  ||
           k == ProgressiveKind::RainbowRatchet;
}

//----------------------------------------------------------------

bool
EnumProgressiveKind::needsNumber(ProgressiveKind k) noexcept
{
    return k == ProgressiveKind::PlaceRun     ||
           k == ProgressiveKind::DontPlaceRun ||
           k == ProgressiveKind::HardwayRun   ||
           k == ProgressiveKind::EasywayRun;
}

//----------------------------------------------------------------

bool
EnumProgressiveKind::validNumber(ProgressiveKind k, unsigned n) noexcept
{
    switch (k)
    {
    case ProgressiveKind::PlaceRun:
    case ProgressiveKind::DontPlaceRun:
        return PointNums.contains(n);
    case ProgressiveKind::HardwayRun:
    case ProgressiveKind::EasywayRun:
        return HardwayNums.contains(n);
    case ProgressiveKind::Count:
    case ProgressiveKind::Invalid:
        return false;
    default:
        return n == 0;
    }
}

//----------------------------------------------------------------

bool
EnumProgressiveKind::dependsOnPoint(ProgressiveKind k) noexcept
{
    return k == ProgressiveKind::PassLineRun ||
           k == ProgressiveKind::DontPassRun ||
           isRatchet(k);
}

//----------------------------------------------------------------

bool
EnumProgressiveKind::followsComeOutRule(ProgressiveKind k) noexcept
{
    return needsNumber(k);
}

//----------------------------------------------------------------

bool
EnumProgressiveKind::canPlace(ProgressiveKind k, unsigned point) noexcept
{
    if (k == ProgressiveKind::Count || k == ProgressiveKind::Invalid)
        return false;
    return !dependsOnPoint(k) || point == 0;
}

//----------------------------------------------------------------
