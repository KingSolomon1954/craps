//----------------------------------------------------------------
//
// File: BetTip.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>
#include <gui/table/BetPlan.h>
#include <gui/table/Bets.h>

namespace Gui {

/// Draws the tip for the location under the mouse: the bet, what it pays,
/// when it wins, the limits, the user's bet there, and what a click does.
void drawBetTip(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                const ShownOffer& offer, const BetPlan& plan, sf::Vector2f mouse);

/// Draws the tip for another player's chip: whose it is, and the bet.
void drawChipTip(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                 const ChipAt& chip, sf::Vector2f mouse);

/// Draws the tip for the title of the progressive strip.
void drawProgressiveTip(Canvas& canvas, const TableStyle& style,
                        const ShownTable& table, sf::Vector2f mouse);

} // namespace Gui

//----------------------------------------------------------------
