//----------------------------------------------------------------
//
// File: TableStyle.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/style/Gradient.h>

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
