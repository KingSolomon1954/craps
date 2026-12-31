//----------------------------------------------------------------
//
// File: Offers.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/automation/AutoOdds.h>
#include <controller/automation/LastFill.h>
#include <controller/automation/QuickBets.h>
#include <gui/model/ShownTable.h>
#include <string>
#include <vector>

namespace Craps { class CrapsTable; }  // fwd

namespace Gui {

/// What the user can bet at every location of the felt, and then on every
/// progressive bet the table has: the engine's limits, whether it allows the bet now, and the user's last fill. Empty
/// when the user is not at the table. Only for the event thread.
std::vector<ShownOffer> copyOffers(const Craps::CrapsTable& table,
                                   const std::string& userId,
                                   const Ctrl::LastFill::LastFills& lastFills);

/// Adds the user's QuickBets, and to the offers of a copied table the AutoOdds
/// that are set for them.
void copyAutomation(ShownTable& copy, const Ctrl::QuickBets& quickBets,
                    const Ctrl::AutoOdds& autoOdds);

} // namespace Gui

//----------------------------------------------------------------
