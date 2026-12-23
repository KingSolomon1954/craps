//----------------------------------------------------------------
//
// File: ProgressiveKind.h
//
//----------------------------------------------------------------

#pragma once

#include <array>
#include <cstddef>
#include <string>

namespace Craps {

/// The progressive bets. See etc/Enhancements-progressive-bets.md.
enum class ProgressiveKind
{
    PassLineRun,     ///< Points made in a row
    DontPassRun,     ///< Seven-outs in a row
    NaturalRun,      ///< Come-out 7 or 11 in a row
    CrapsRun,        ///< Come-out 2 or 3 in a row (12 is a push)
    FieldRun,        ///< Field wins in a row
    DontFieldRun,    ///< Rolls of 5, 6, 7 or 8 in a row
    PlaceRun,        ///< A number rolled before a 7
    DontPlaceRun,    ///< Other point numbers rolled before a 7 or the number
    HardwayRun,      ///< A number rolled the hard way, before a 7 or easy way
    EasywayRun,      ///< A number rolled the easy way, before a 7 or hard way
    PointRatchet,    ///< Different point numbers rolled in a point cycle
    EdgeRatchet,     ///< Different 2, 3, 11, 12 rolled in a point cycle
    RainbowRatchet,  ///< Different numbers of both kinds in a point cycle
    Count,           ///< Always last, tells how many kinds exist
    Invalid          ///< Used for conversion errors
};

namespace EnumProgressiveKind {

    /// For iterating
    constexpr const std::array<ProgressiveKind, 13> enumerators
    {
        ProgressiveKind::PassLineRun,
        ProgressiveKind::DontPassRun,
        ProgressiveKind::NaturalRun,
        ProgressiveKind::CrapsRun,
        ProgressiveKind::FieldRun,
        ProgressiveKind::DontFieldRun,
        ProgressiveKind::PlaceRun,
        ProgressiveKind::DontPlaceRun,
        ProgressiveKind::HardwayRun,
        ProgressiveKind::EasywayRun,
        ProgressiveKind::PointRatchet,
        ProgressiveKind::EdgeRatchet,
        ProgressiveKind::RainbowRatchet
    };

    /// "PassLineRun". The name used in YAML and in code.
    std::string     toString(ProgressiveKind k)                noexcept;
    /// "PassLine Run". The name shown to the player.
    std::string     displayName(ProgressiveKind k)             noexcept;
    ProgressiveKind fromString(const std::string& s)           noexcept;

    /// A Ratchet counts different numbers in one point cycle
    bool isRatchet(ProgressiveKind k)                          noexcept;

    /// The bet is bet on one number, 4 to 10 (Place, DontPlace) or
    /// 4, 6, 8, 10 (Hardway, Easyway). See validNumber().
    bool needsNumber(ProgressiveKind k)                        noexcept;

    /// Whether n may be chosen. Kinds that take no number accept only 0.
    bool validNumber(ProgressiveKind k, unsigned n)            noexcept;

    /// Odds depend on the point that is on. These can only be placed on a
    /// come-out roll, and cannot be removed below the lowest tier while a
    /// point is on. PassLine Run, DontPass Run and the Ratchets.
    bool dependsOnPoint(ProgressiveKind k)                     noexcept;

    /// The bet tracks an ordinary bet, so the table's come-out rule for that
    /// bet decides whether it works on a come-out roll: the Place, DontPlace,
    /// Hardway and Easyway Runs.
    bool followsComeOutRule(ProgressiveKind k)                 noexcept;

    /// May be placed now. point is 0 on a come-out roll.
    bool canPlace(ProgressiveKind k, unsigned point)           noexcept;

} // namespace EnumProgressiveKind

} // namespace Craps

//----------------------------------------------------------------
