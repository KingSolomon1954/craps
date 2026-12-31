//----------------------------------------------------------------
//
// File: ProgressivePayouts.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>
#include <string>
#include <vector>

namespace Gui {

/// One line of the payouts page
struct PayoutRow
{
    std::string              name;    ///< "Place Run 4 and 10"
    std::vector<std::string> pays;    ///< By count, from 1. Empty below the first.
    std::string              bonus;   ///< Empty when there is none
};

/// What every progressive bet pays at this table. The numbers of a bet that pay
/// the same share a line.
std::vector<PayoutRow> payoutRows(const ShownTable& table);

/// Draws them as the other page of the progressive bets window. The canvas starts
/// at the corner of the window.
void drawPayouts(Canvas& canvas, const TableStyle& style, const ShownTable& table);

/// The button that changes between the pages, from the corner of the window
sf::FloatRect payoutsButton();
void drawPayoutsButton(Canvas& canvas, const TableStyle& style, bool onPayouts, bool lit);

} // namespace Gui

//----------------------------------------------------------------
