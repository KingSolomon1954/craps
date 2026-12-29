//----------------------------------------------------------------
//
// File: Offers.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/automation/LastFill.h>
#include <gui/model/ShownTable.h>
#include <string>
#include <vector>

namespace Craps { class CrapsTable; }  // fwd

namespace Gui {

/// What the user can bet at every location of the felt: the engine's
/// limits, whether it allows the bet now, and the user's last fill. Empty
/// when the user is not at the table. Only for the event thread.
std::vector<ShownOffer> copyOffers(const Craps::CrapsTable& table,
                                   const std::string& userId,
                                   const Ctrl::LastFill::LastFills& lastFills);

} // namespace Gui

//----------------------------------------------------------------
