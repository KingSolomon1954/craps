//----------------------------------------------------------------
//
// File: TakeDownAll.h
//
//----------------------------------------------------------------

#pragma once

#include <gen/MoneyUtils.h>
#include <string>

namespace Craps { class CrapsTable; class Player; }

namespace Ctrl {

/// What takeDownAll() did, or would do
struct TakenDown
{
    unsigned   down     = 0;      ///< Bets taken down
    unsigned   odds     = 0;      ///< Bets that stay, but whose odds came down
    unsigned   stay     = 0;      ///< Bets that have to stay, those with odds too
    Gen::Money returned = 0;      ///< Money back to the player

    bool        nothing() const { return down == 0 && odds == 0; }
    std::string what()    const;  ///< "3 bets and the odds on 1 more, $82 back."
    std::string stays()   const;  ///< "1 has to stay.", or empty
    std::string message() const;  ///< "Took down " and both of them
};

/// Takes down every bet of the player that the rules let go, progressive ones
/// too, and the odds of a Pass Line or Come bet that has to stay. Recorded as one undo step. A progressive bet that has been through a
/// roll comes down as well, but is not in the step, because it cannot be put back.
TakenDown takeDownAll(Craps::Player& player, const Craps::CrapsTable& table);

} // namespace Ctrl

//----------------------------------------------------------------
