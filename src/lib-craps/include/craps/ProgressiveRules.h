//----------------------------------------------------------------
//
// File: ProgressiveRules.h
//
//----------------------------------------------------------------

#pragma once

#include <craps/ProgressiveKind.h>
#include <craps/ProgressiveLadder.h>
#include <gen/MoneyUtils.h>
#include <map>
#include <string>
#include <yaml-cpp/yaml.h>

namespace Craps {

/*-----------------------------------------------------------*//**

@struct ProgressiveRules

@brief The table's rules for progressive bets

Part of TableRules, in its optional "progressive" YAML key. A table that
does not mention progressive bets gets the defaults here, which are the
standard ladders at a 1.5% house edge.

@li Wager limits apply to every progressive bet. Payouts are in whole
    dollars rounded down, so rounding never favors the player but costs a
    small wager more than the ladder's 1.5% house edge. That is why the
    default minimum is $5 and not $1.
@li comeOutWorks says whether the Place, DontPlace, Hardway and Easyway
    Runs count rolls made while no point is on. The defaults match the
    ordinary bets: Place and DontPlace off, Hardway and Easyway on.
@li ladders replaces the standard ladder. The key is the kind name
    ("PassLineRun"), or the kind name followed by the number for a bet on a
    number ("PlaceRun6"); the number-specific key wins.

*/
struct ProgressiveRules
{
    /// The wager field of the status window is two digits wide
    static constexpr Gen::Money MaxWager = 99;

    struct WagerLimit
    {
        Gen::Money minimum   = 5;
        Gen::Money maximum   = MaxWager;
        Gen::Money increment = 1;
    };

    WagerLimit wager{};
    bool placeRunComeOut     = false;
    bool dontPlaceRunComeOut = false;
    bool hardwayRunComeOut   = true;
    bool easywayRunComeOut   = true;
    std::map<std::string, ProgressiveLadder> ladders{};

    /// The ladder for this bet: the table's own if it has one, else standard
    ProgressiveLadder ladderFor(ProgressiveKind kind, unsigned number) const;

    /// Whether this kind counts rolls made on a come-out. Only meaningful for
    /// the kinds that follow the come-out rule
    bool worksOnComeOut(ProgressiveKind kind) const;

    /// Dollars won by a wager at centi hundredths, rounded down
    static Gen::Money winFor(Gen::Money wager, unsigned centi);

    /// Empty if the wager is allowed, otherwise the reason it is not
    std::string checkWager(Gen::Money amount) const;

    YAML::Node toYAML() const;
    void fromYAML(const YAML::Node& node);   // throws std::runtime_error
    void validate() const;                   // throws std::runtime_error
};

} // namespace Craps

//----------------------------------------------------------------
