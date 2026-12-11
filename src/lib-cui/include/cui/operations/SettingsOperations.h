//----------------------------------------------------------------
//
// File: SettingsOperations.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/automation/AutoRollClock.h>
#include <cui/operations/Operation.h>

namespace Cui {

//
// The settings that are one pick list and one request. Each shows the
// choices, marks the current one, and on a pick sends the new value to
// the Controller. The picker pops itself, which returns to the menu
// that started it. Cancelling changes nothing.
//

/// Pick what the buddy players do when the user player changes tables
class BuddyFollowOperation : public Operation
{
public:
    void start() override;
    void onPick(bool accepted, const Craps::PlayerId& playerId,
                Craps::BetId betId, std::size_t tag) override;
};

/// @brief Pick how fast the dice roll animation plays
///
/// The setting applies to the rest of this game and is remembered for
/// the next one.
class AnimationSpeedOperation : public Operation
{
public:
    void start() override;
    void onPick(bool accepted, const Craps::PlayerId& playerId,
                Craps::BetId betId, std::size_t tag) override;
};

/// @brief Change how buddy shooters roll the dice by themselves
///
/// The list shows the five settings with their values. A pick flips a
/// yes or no setting, or asks for a number, and then the list comes
/// back, so several can be changed in one visit. Esc leaves. The
/// changes hold for the rest of this game; config.yaml has the ones
/// that last.
class BuddyRollsOperation : public Operation
{
public:
    void start() override;
    void onPick(bool accepted, const Craps::PlayerId& playerId,
                Craps::BetId betId, std::size_t tag) override;
    void onText(bool accepted, const std::string& text) override;

private:
    void apply(const char* what, const std::string& value);

    Ctrl::BuddyRollSettings settings_;
    std::size_t             last_ = 0;    // Item the list returns to
};

/// Pick how the roll history lists the rolls.
class RollHistoryFormatOperation : public Operation
{
public:
    void start() override;
    void onPick(bool accepted, const Craps::PlayerId& playerId,
                Craps::BetId betId, std::size_t tag) override;
};

} // namespace Cui

//----------------------------------------------------------------
