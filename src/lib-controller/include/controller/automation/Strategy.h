//----------------------------------------------------------------
//
// File: Strategy.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/automation/BetSpec.h>
#include <craps/EnumBetName.h>
#include <craps/ProgressiveKind.h>
#include <gen/MoneyUtils.h>
#include <yaml-cpp/yaml.h>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

namespace Ctrl {

/// @brief One bet of a buddy plan
///    
/// The amount is either a number of units (a unit is the 
/// table minimum for that bet) or fixed dollars. Exactly one is set.
struct UnitBet
{
    BetName    betName = BetName::Invalid;
    unsigned   pivot   = 0;
    bool       isOdds  = false;
    /// A progressive bet, which has no BetName. Then pivot is its number
    /// (0 if it has none), and betName is Invalid.
    Craps::ProgressiveKind progressive = Craps::ProgressiveKind::Invalid;
    unsigned   units   = 0;
    Gen::Money dollars = 0;

    bool inUnits() const { return units != 0; }
    bool isProgressive() const
    {
        return progressive != Craps::ProgressiveKind::Invalid;
    }

    /// "5u" or "25"
    std::string amountText() const;

    /// Reads "5u", "25" or "$25". Returns "" on success, otherwise why not.
    static std::string parseAmount(const std::string& text,
                                   unsigned& units, Gen::Money& dollars);
};

/// A named list of bets, like a QuickBets entry but with units
struct UnitPlan
{
    std::string          name;
    std::vector<UnitBet> bets;
};

/// When a rule is looked at
enum class Trigger { ComeOut, PointOn, EveryRoll, Joined };

/// Who has to be shooting for a rule to apply
enum class ShooterIs { Any, Self, Other };

/// What a rule does
enum class ActionKind { Nothing, Plan, AutoOdds, TakeDown };

std::string triggerToString(Trigger t);
std::string shooterToString(ShooterIs s);
/// Lets doctest show them when a check fails
inline std::ostream& operator<<(std::ostream& os, Trigger t)   { return os << triggerToString(t); }
inline std::ostream& operator<<(std::ostream& os, ShooterIs s) { return os << shooterToString(s); }

std::optional<Trigger>   parseTrigger(const std::string& text);
std::optional<ShooterIs> parseShooterIs(const std::string& text);

/// A rule that applies on some of the times it is considered, in a fixed
/// pattern: 'bet' times, then 'sit' times out, and again. {3, 2} is three
/// of every five, {1, 2} is once in three. The first turn is a bet turn.
struct RuleCycle
{
    unsigned bet = 1;      ///< At least 1
    unsigned sit = 0;
};

/// Used with betting automation
struct Rule
{
    Trigger     trigger    = Trigger::EveryRoll;
    double      chance     = 100.0;            ///< Percent, 0 to 100
    std::optional<RuleCycle> cycle;            ///< Only some of the turns
    ShooterIs   shooter    = ShooterIs::Any;
    std::optional<Gen::Money> minBalance;
    std::optional<Gen::Money> maxBalance;
    std::optional<unsigned>   maxBets;         ///< Skip when this many bets are up
    ActionKind  action     = ActionKind::Nothing;
    std::string plan;                          ///< For ActionKind::Plan
};

/// A buddy's cooling off. After 'after' losses in a row of its own bet
/// 'bet' (PassLine or DontPass), it bets nothing until 'cycles' point
/// cycles, as the table plays them, have finished.
struct SitOut
{
    BetName  bet    = BetName::PassLine;
    unsigned after  = 0;
    unsigned cycles = 0;
};

/// When a buddy quits betting, measured by the session net
struct StrategyLimits
{
    std::optional<Gen::Money> stopWin;         ///< Stop when up this much
    std::optional<Gen::Money> stopLoss;        ///< Stop when down this much
};

class Strategy
{
public:
    bool                  playing = false;     ///< Buddy bets by itself
    std::vector<UnitPlan> plans;
    std::vector<Rule>     rules;
    StrategyLimits        limits;
    std::optional<SitOut> sitOut;

    const UnitPlan* findPlan(const std::string& name) const;
    bool empty() const { return rules.empty(); }

    YAML::Node toYAML() const;

    /// Replaces the contents. Forgiving: unusable parts are logged and
    /// skipped, a missing or bad section gives an empty strategy.
    void fromYAML(const YAML::Node& node);
};

/*-----------------------------------------------------------*//**

@class Strategy

@brief A buddy's automatic betting rules, plain data

Held by PlayerPrefs, saved as the "Automation" key of Prefs. Deciding
what to do with it is BuddyBrain's job. Example:

@code
Automation:
  playing: true
  plans:
    - name: DontLine
      bets:
        - { betName: DontPass, amount: 5u }
        - { betName: Any711,   amount: 1u }
  rules:
    - { trigger: ComeOut,   action: { plan: DontLine } }
    - { trigger: EveryRoll, chance: 50, shooter: other, action: { autoOdds: true } }
    - { trigger: PointOn, cycle: { bet: 1, sit: 2 }, action: { plan: DontLine } }
  limits: { stopWin: 300, stopLoss: 200 }
  sitOut: { bet: PassLine, after: 3, cycles: 2 }
@endcode

Amounts: "5u" is five units, a plain number is dollars. A rule action
is plan (by name), autoOdds, takeDown, or nothing at all.

*/

} // namespace Ctrl

//----------------------------------------------------------------
