//----------------------------------------------------------------
//
// File: WindowRollHistory.h
//
//----------------------------------------------------------------

#pragma once

#include <cui/bases/PanelBase.h>
#include <cui/layouts/LayoutCrapsScreen.h>
#include <controller/configuration/RollHistoryFormat.h>
#include <craps/RollRecorder.h>

namespace Cui
{

/// Display history of dice rolls
class WindowRollHistory : PanelBase
{
public:
    /// @name Lifecycle
    /// @{
   ~WindowRollHistory() = default;
    /// @}

    /// @name Modifiers
    /// @{
    void draw() override;
    /// @}

    /// @name Observers
    /// @{
    static WindowRollHistory& instance();
    /// @}

private:
    struct Layout
    {
        using L = LayoutCrapsScreen;

        // Sizing and location based on LayoutCrapsScreen
        static constexpr int rollHistTopRow   = L::rollHistBorderTopRow   + 1;
        static constexpr int rollHistBotRow   = L::rollHistBorderBotRow   - 1;
        static constexpr int rollHistLeftCol  = L::rollHistBorderLeftCol  + 1;
        static constexpr int rollHistRightCol = L::rollHistBorderRightCol - 1;
        static constexpr int rollHistHeight   = rollHistBotRow   - rollHistTopRow  + 1;
        static constexpr int rollHistWidth    = rollHistRightCol - rollHistLeftCol + 1;
    };

    using Roll = Craps::RollRecord;   // Kept by the table, shared with Deep Roll History

    using Format = Ctrl::RollHistoryFormat;   // From Control, Configure menu

    static constexpr std::size_t CharLimit = Layout::rollHistWidth - 2;  // space on either side

private:
    WindowRollHistory();
    void drawExternalJunctions();
    void drawInternalBorders();
    void drawStaticContent();
    void populate();

    void attrOn (const Roll& r);
    void attrOff(const Roll& r);
    std::string format(Format fmt, const Roll& r) const;
};

} // namespace Cui

//----------------------------------------------------------------
