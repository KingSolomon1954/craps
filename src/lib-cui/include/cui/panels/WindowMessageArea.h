//----------------------------------------------------------------
//
// File: WindowMessageArea.h
//
//----------------------------------------------------------------
#pragma once

#include <cui/bases/PanelBase.h>
#include <cui/layouts/LayoutCrapsScreen.h>
#include <cui/core/MessageLog.h>
#include <controller/core/GameMessage.h>

namespace Cui
{

class WindowMessageArea : public PanelBase
{
public:
    /// @name Lifecycle
    /// @{
   ~WindowMessageArea() = default;
    /// @}

    /// @name Modifiers
    /// @{
    void draw() override;

    /// Add a message at the bottom of the area. Does not redraw: the
    /// caller redraws, as with every other panel.
    void post(const Ctrl::GameMessage& msg);

    /// Scroll keys: Up, Down, PgUp, PgDn, Home, End. Returns true if
    /// the key was one of them. Caller redraws.
    bool handleKey(int ch) override;

    /// Forget all messages. For a fresh session.
    void clear();
    /// @}

    /// @name Observers
    /// @{
    static WindowMessageArea& instance();
    /// @}

private:
    struct Layout
    {
        using L = LayoutCrapsScreen;
        // Sizing and location based on LayoutCrapsScreen
        static constexpr int topRow   = L::messageBorderTopRow   + 1;
        static constexpr int botRow   = L::messageBorderBotRow   - 1;
        static constexpr int leftCol  = L::messageBorderLeftCol  + 1;
        static constexpr int rightCol = L::messageBorderRightCol - 1;
        static constexpr int height   = botRow   - topRow  + 1;
        static constexpr int width    = rightCol - leftCol + 1;

        // One blank column each side. The left one holds the marker for
        // the newest message. The right one holds the "more above/below"
        // arrows.
        static constexpr int textCol   = 1;
        static constexpr int textWidth = width - 2;
        static_assert(height == 13);
        static_assert(width  == 68);
    };

private:
    WindowMessageArea();
    attr_t attrFor(Ctrl::MessageCategory cat,
                   const Ctrl::MessageSegment& seg) const;
};

/*-----------------------------------------------------------*//**

@class WindowMessageArea

@brief Panel listing recent game-play messages, newest at the bottom

@li The player's running commentary: bets made, feedback, buddy
    activity, table changes, milestones. Not for errors or logging.
@li Content lives in MessageLog. This class draws it and handles the
    scroll keys.
@li Callers on the CUI thread use post(). The Controller's
    UslGameMessage event reaches it through WorkOrderDispatcher.
@li The Model knows nothing about it.
*/

} // namespace Cui

//----------------------------------------------------------------
