//----------------------------------------------------------------
//
// File: TableScreen.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownTable.h>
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
    void draw(Canvas& canvas, const ShownTable& table) const;
    /// @}

private:
    TableStyle  style_;
    TableLayout layout_;

    void drawBars       (Canvas& canvas, const ShownTable& table) const;
    void drawRail       (Canvas& canvas) const;
    void drawFelt       (Canvas& canvas) const;
    void drawNumbers    (Canvas& canvas, unsigned point) const;
    void drawMarker     (Canvas& canvas, sf::Vector2f center, bool on) const;
    void drawLines      (Canvas& canvas) const;
    void drawField      (Canvas& canvas, const ShownTable& table) const;
    void drawHardways   (Canvas& canvas) const;
    void drawOneRolls   (Canvas& canvas) const;
    void drawProgressive(Canvas& canvas) const;
    void titleCell(Canvas& canvas, const sf::FloatRect& area,
                   const std::string& words) const;
};

/*-----------------------------------------------------------*//**

@class TableScreen

@brief Draws the table: the bars, the rail, the seats, and the felt.

The places of the bets come from TableLayout, the colors from TableStyle,
and everything that can change from the ShownTable. Chips, the house and
the roll history are not drawn yet.

*/

} // namespace Gui

//----------------------------------------------------------------
