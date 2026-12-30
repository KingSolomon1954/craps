//----------------------------------------------------------------
//
// File: BetStatsPanel.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>

namespace Gui {

/// Draws a panel about the bet at a location: its rules and house edge, and how
/// the user's bets there, and the dice, did this session. The corner is where it
/// is asked to be, and it is moved as needed to stay on the screen.
void drawBetStats(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                  const ShownOffer& offer, sf::Vector2f corner);

} // namespace Gui

//----------------------------------------------------------------
