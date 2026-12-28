//----------------------------------------------------------------
//
// File: View.h
//
//----------------------------------------------------------------

#pragma once

namespace Ctrl {

class View
{
public:
    /// @name Lifecycle
    /// @{
    virtual ~View() = default;
    virtual void start() = 0;
    virtual void shutdown() = 0;
    /// @}
};

/*-----------------------------------------------------------*//**

@class View

@brief What GameMain needs from a user interface.

Each program hands its own View to GameMain, so the Controller does not
know, or link, any user interface.

@li start() is called once, on the main thread, when the configuration,
    the table and the players exist. It opens the user interface, starts
    its thread and returns. It throws when the user interface cannot
    start.
@li shutdown() is called once, on the main thread, when the game ends. When
    it returns, nothing in the View reads the model any more.

Constructing a View must not do any work. It is constructed ahead of
everything else, before the command line is read.

*/

} // namespace Ctrl

//----------------------------------------------------------------
