//----------------------------------------------------------------
//
// File: DialogDeepPointHistory.h
//
//----------------------------------------------------------------

#pragma once

#include <cui/bases/DialogBase.h>
#include <cui/core/CuiStructs.h>
#include <craps/PointRecorder.h>
#include <string>

//----------------------------------------------------------------

namespace Cui {

class DialogDeepPointHistory : public DialogBase
{
public:
    /// @name Lifecycle
    /// @{
   ~DialogDeepPointHistory() = default;
    static DialogDeepPointHistory& instance();
    DialogDeepPointHistory(const DialogDeepPointHistory&)            = delete;
    DialogDeepPointHistory& operator=(const DialogDeepPointHistory&) = delete;
    DialogDeepPointHistory(DialogDeepPointHistory&&)                 = delete;
    DialogDeepPointHistory& operator=(DialogDeepPointHistory&&)      = delete;
    /// @}

    /// @name Modifiers
    /// @{
    void show();                               // Pops up over the current surface
    void draw()                          override;
    bool handleKey(int ch)               override;
    void setLocation(WindowPosition pos) override;
    /// @}

    /// @name Observers
    /// @{
    LocationRequest getLocationRequest() const override;

    /// A cell's text, centered in its column: " 4 ", "10", "Winner"
    static std::string centered(const std::string& text, int width);
    static std::string resultText(const Craps::PointRecord& e);
    /// @}

private:
    DialogDeepPointHistory();

    // Inside widths of the four columns
    static constexpr int NumW    = 4;
    static constexpr int PointW  = 7;
    static constexpr int SpanW   = 7;
    static constexpr int ResultW = 8;
    static constexpr int Rows    = static_cast<int>(Craps::PointRecorder::Capacity);
    static constexpr int WinCols = 1 + NumW + 1 + PointW + 1 + SpanW + 1 + ResultW + 1;
    static constexpr int WinRows = 5 + Rows + 3;   // title, header, rows, prompt

    WindowPosition winPos_{};
    WindowSize     winSize_{WinRows, WinCols};

    void drawBorders();
    void drawRows();
    void back();
};

/*-----------------------------------------------------------*//**

@class DialogDeepPointHistory

@brief Popup listing the last 20 point cycles

@li Reads the table's point cycles through ShownRolls; keeps nothing of
    its own.
@li Row 1 is the most recent. A row is colored as the point winner or
    the seven out is in the roll history.
@li Does not depend on any menu. Whatever menu offers it calls show().
*/

} // namespace Cui

//----------------------------------------------------------------
