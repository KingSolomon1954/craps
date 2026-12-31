//----------------------------------------------------------------
//
// File: BetOdds.h
//
//----------------------------------------------------------------

#pragma once

#include <craps/EnumBetName.h>
#include <craps/TableRules.h>

namespace Craps {

struct BetOdds
{
    double   winRate   = 0.0;  ///< Of the bets that are decided, 0 to 1
    double   houseEdge = 0.0;  ///< The house's part of each dollar bet, 0 to 1
    double   profit    = 0.0;  ///< The player's, for each dollar decided
    unsigned against   = 0;    ///< True odds, such as 6 to 5 against. 0 when
    unsigned infavor   = 0;    ///< the bet is not won in just one way.

    static BetOdds of(BetName name, unsigned number, const TableRules& rules);
};

/*-----------------------------------------------------------*//**

@struct BetOdds

@brief The mathematics of a bet, from the dice and the rules of the table.

The number is that of a Place, Buy, Lay or Hardway bet. For PassLine, DontPass,
Come and DontCome it is the point: with 0 the figures are for the whole bet from
its first roll, and otherwise for those that have come to that point. The house
edge is always that of the whole bet, and never includes odds, which are fair.

A DontPass or DontCome bet that is pushed by a 12 is not decided. So its profit
for each dollar decided is a little lower than the house edge says.

The commission of a Buy or Lay bet is taken as the exact percentage. The game
takes whole dollars, so small bets do a little better or worse.

A World bet that breaks even on a 7 counts as won, as it does in the statistics.

*/

} // namespace Craps

//----------------------------------------------------------------
