//----------------------------------------------------------------
//
// File: DialogProgressiveBets.h
//
//----------------------------------------------------------------

#pragma once

#include <cui/bases/DialogBase.h>
#include <cui/core/CuiStructs.h>
#include <ncurses.h>
#include <string>
#include <vector>

//----------------------------------------------------------------

namespace Cui {

class DialogProgressiveBets : public DialogBase
{
public:
    /// The two pages. [p] and [m] switch between them.
    enum class Page
    {
        MyBets,    ///< The player's progressive bets and how they stand
        Payouts    ///< What every progressive bet pays at this table
    };

    /// One line of a page
    struct Row
    {
        std::string text;
        attr_t      attr = 0;
    };

    static constexpr int ListRows = 19;
    static constexpr int WinRows  = 3 + 1 + ListRows + 3;  // title, list, footer
    static constexpr int WinCols  = 78;
    static constexpr int InnerCols = WinCols - 4;

    /// @name Lifecycle
    /// @{
   ~DialogProgressiveBets() = default;
    static DialogProgressiveBets& instance();
    DialogProgressiveBets(const DialogProgressiveBets&)            = delete;
    DialogProgressiveBets& operator=(const DialogProgressiveBets&) = delete;
    DialogProgressiveBets(DialogProgressiveBets&&)                 = delete;
    DialogProgressiveBets& operator=(DialogProgressiveBets&&)      = delete;
    /// @}

    /// @name Modifiers
    /// @{
    void show(Page page);                      // Pops up over the current surface
    void draw()                          override;
    bool handleKey(int ch)               override;
    void setLocation(WindowPosition pos) override;
    /// @}

    /// @name Observers
    /// @{
    LocationRequest getLocationRequest() const override;
    /// @}

private:
    DialogProgressiveBets();

    std::vector<Row> myBetsRows() const;
    std::vector<Row> payoutRows() const;
    void drawBorders();
    void drawRows(const std::vector<Row>& rows);
    void scrollBy(int delta);
    void back();

    WindowPosition winPos_{};
    WindowSize     winSize_{WinRows, WinCols};
    Page           page_ = Page::MyBets;
    std::size_t    top_  = 0;       // First row shown
    std::size_t    numRows_ = 0;    // Rows on the page, as of the last draw
};

/*-----------------------------------------------------------*//**

@class DialogProgressiveBets

@brief Shows the player's progressive bets, or what they all pay

@li View only: nothing here changes a bet or rolls the dice. Bets are
    placed and taken down from MenuProgressive.
@li MyBets lists each of the player's progressive bets with its wager,
    count, what it pays now, the next tier and whether it can come down.
@li Payouts lists every progressive bet and its ladder, as this table
    has set them.
@li Up/Down, Page Up/Page Down, Home, End scroll a long page.
@li Reads the Controller each time it draws and keeps nothing of its own.
@li The layout is built as text rows, so both pages scroll the same way.

*/

} // namespace Cui

//----------------------------------------------------------------
