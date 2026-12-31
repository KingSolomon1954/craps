//----------------------------------------------------------------
//
// File: BetTip.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/Hands.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>
#include <gui/table/BetPlan.h>
#include <gui/table/Bets.h>
#include <cstddef>
#include <string>
#include <vector>

namespace Gui {

/// Draws the tip for the location under the mouse: the bet, what a click
/// does, what it pays, when it wins, the limits, and the user's bet there.
void drawBetTip(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                const ShownOffer& offer, const BetPlan& plan, sf::Vector2f mouse);

/// Draws the tip for a chip, the user's own too: whose it is, and the bet.
void drawChipTip(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                 const ChipAt& chip, sf::Vector2f mouse);

/// Draws the panel for the player at a seat: the full name, and the same
/// numbers as the console's Player area.
void drawPlayerTip(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                   std::size_t seat, sf::Vector2f mouse);

/// Draws the tip for the roll history: what its colors mean.
void drawRollTip(Canvas& canvas, const TableStyle& style, sf::Vector2f mouse);

/// Draws the tip for a part of a shooter's hand: every roll in it.
void drawHandTip(Canvas& canvas, const TableStyle& style, const HandPart& part,
                 sf::Vector2f mouse);

/// Draws a tip with these lines, the first one as its title.
void drawWordsTip(Canvas& canvas, const TableStyle& style,
                  const std::vector<std::string>& words, sf::Vector2f mouse);

/// Draws the tip for a player's marker in the progressive window.
void drawMarkerTip(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                   std::size_t seat, const ShownProgressive& bet, sf::Vector2f mouse);

/// Draws the tip for one box of a progressive bet: what it counts and pays.
void drawLadderTip(Canvas& canvas, const TableStyle& style, const ShownLadder& ladder,
                   unsigned count, sf::Vector2f mouse);

/// Draws the tip for the title of the progressive strip.
void drawProgressiveTip(Canvas& canvas, const TableStyle& style,
                        const ShownTable& table, bool isOpen, sf::Vector2f mouse);

} // namespace Gui

//----------------------------------------------------------------
