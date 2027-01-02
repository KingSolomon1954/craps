//----------------------------------------------------------------
//
// File: TableStyle.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/style/Gradient.h>
#include <array>

namespace Gui {

/// A chip of one value, in dollars
struct ChipStyle
{
    unsigned value;
    Gradient color;
};

struct TableStyle
{
    sf::Color background;  ///< Behind everything, and around the table
    Glow      felt;
    Glow      rail;
    Gradient  feltTitle;   ///< Cells of the felt that take no bets
    Gradient  bar;         ///< Menus, information areas, bottom strip
    Gradient  gold;        ///< Borders and most lettering
    Gradient  white;       ///< Lines of the felt and other lettering
    Gradient  die;
    Gradient  dieEdge;
    Gradient  throwFelt;   ///< Of the dice window
    sf::Color bumper;      ///< The rubber wall there
    Gradient  win;
    Gradient  lose;
    Gradient  point;       ///< A point being made, and the come out
    Gradient  sevenOut;    ///< Behind black lettering
    Gradient  pointOn;     ///< Bars of rolls, behind white lettering
    Gradient  emptyBar;    ///< The rest of a bar
    Gradient  gridLine;    ///< Thin lines behind a chart
    Gradient  openSeat;
    Gradient  off;         ///< A button that does nothing now
    Gradient  hot;         ///< A button under the mouse
    Gradient  roll;        ///< The button that rolls the dice
    Gradient  rollDim;     ///< In the air, or the part of a wait that is over
    Gradient  rollHot;     ///< The same, under the mouse
    Gradient  windowTitle; ///< Only for windows
    Gradient  betBox;      ///< Of a progressive bet: takes the bet,
    Gradient  countBox;    ///< a count that does not pay,
    Gradient  payBox;      ///< and one that does
    sf::Color glint;       ///< Added to the blue of a location that takes a bet: purple
    std::array<Gradient, 6> seats;  ///< Each seat's own color

    std::array<ChipStyle, 4> chips; ///< From the smallest value up

    const ChipStyle& chipFor(unsigned amount) const;
    static TableStyle royalBlue();
};

/*-----------------------------------------------------------*//**

@struct TableStyle

@brief All the colors of one table.

Everything that draws takes its colors from here, so another table is
another TableStyle. royalBlue() is the Las Vegas Strip.

chipFor() is the largest chip that is not more than the amount.

*/

} // namespace Gui

//----------------------------------------------------------------
