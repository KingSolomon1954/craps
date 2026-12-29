//----------------------------------------------------------------
//
// File: TableScreen.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/style/TableStyle.h>
#include <gui/table/TableLayout.h>

namespace Gui {

class TableScreen
{
public:
    /// @name Lifecycle
    /// @{
    explicit TableScreen(const TableStyle& style);
    /// @}

    /// @name Observers
    /// @{
    const TableStyle& style() const { return style_; }
    void draw(Canvas& canvas) const;
    /// @}

private:
    TableStyle  style_;
    TableLayout layout_;

    void drawBars       (Canvas& canvas) const;
    void drawRail       (Canvas& canvas) const;
    void drawFelt       (Canvas& canvas) const;
    void drawNumbers    (Canvas& canvas) const;
    void drawLines      (Canvas& canvas) const;
    void drawHardways   (Canvas& canvas) const;
    void drawOneRolls   (Canvas& canvas) const;
    void drawProgressive(Canvas& canvas) const;
    void titleCell(Canvas& canvas, const sf::FloatRect& area,
                   const std::string& words) const;
};

/*-----------------------------------------------------------*//**

@class TableScreen

@brief Draws the table: the bars, the rail, and the felt with its lettering.

The places of the bets come from TableLayout and the colors from
TableStyle. Players, chips and numbers that change are not drawn yet.

*/

} // namespace Gui

//----------------------------------------------------------------
