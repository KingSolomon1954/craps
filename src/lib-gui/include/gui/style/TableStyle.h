//----------------------------------------------------------------
//
// File: TableStyle.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/style/Gradient.h>
#include <array>

namespace Gui {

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
    Gradient  win;
    Gradient  lose;
    Gradient  point;       ///< A point being made, and the come out
    Gradient  openSeat;
    std::array<Gradient, 6> seats;  ///< Each seat's own color

    static TableStyle royalBlue();
};

/*-----------------------------------------------------------*//**

@struct TableStyle

@brief All the colors of one table.

Everything that draws takes its colors from here, so another table is
another TableStyle. royalBlue() is the Las Vegas Strip.

*/

} // namespace Gui

//----------------------------------------------------------------
