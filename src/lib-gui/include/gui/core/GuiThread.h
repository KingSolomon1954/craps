//----------------------------------------------------------------
//
// File: GuiThread.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/core/TableWatcher.h>
#include <atomic>
#include <filesystem>
#include <future>
#include <thread>

namespace Gui {

class GuiThread
{
public:
    /// @name Lifecycle
    /// @{
    GuiThread() = default;
   ~GuiThread();
    GuiThread(const GuiThread&) = delete;
    GuiThread& operator=(const GuiThread&) = delete;
    void start();
    void shutdown();
    /// @}

private:
    std::thread       thread_;
    std::atomic<bool> stopRequested_{false};
    TableWatcher      watcher_;

    struct Dirs
    {
        std::filesystem::path fonts;
        std::filesystem::path state;
    };
    void threadFunc(std::promise<void> opened, const Dirs& dirs);
    void run(std::promise<void>& opened, const Dirs& dirs);
};

/*-----------------------------------------------------------*//**

@class GuiThread

@brief The one thread that owns the window and draws in it.

@li start() returns once the window is open. It throws std::runtime_error
    when there is no display, a font is missing, or the window cannot be
    opened.
@li It draws from the copies of the table that TableWatcher makes, and never
    reads the model.
@li It starts with what GuiMemory remembers, and keeps that at the end.
@li Closing the window asks the Controller to end the game. The window
    itself goes away in shutdown(), which the Controller calls.

*/

} // namespace Gui

//----------------------------------------------------------------
