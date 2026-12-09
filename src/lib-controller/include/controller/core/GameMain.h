//----------------------------------------------------------------
//
// File: GameMain.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/configuration/UserState.h>
#include <gen/SignalHandler.h>

namespace Gen {
    class BuildInfo;    // fwd
    class EventManager; // fwd
}

namespace Craps {
    class CrapsTable;   // fwd
}

namespace Ctrl {

class ConfigManager;  // fwd
class EventHandler;   // fwd
class PlayerManager;  // fwd
class TableManager;   // fwd
    
class GameMain
{
public:
    /// @name Lifecycle
    /// @{
    GameMain(int argc, char* argv[]);
   ~GameMain() = default;
    void terminateApp();
    /// @}

    /// @name Modifiers
    /// @{
    /// @}

    /// @name Observers
    /// @{
    static GameMain* instance();
    /// @}

private:
    static GameMain*      instancePtr_;
    Gen::SignalHandler    signalHandler_;
    
    Gen::BuildInfo*       initBuildInfo();
    Ctrl::ConfigManager*  initConfigManager(int argc, char* argv[]);
    Ctrl::EventHandler*   initEventHandler();
    Ctrl::TableManager*   initTableManager();
    Ctrl::PlayerManager*  initPlayerManager();
    
    void                  initView();
    void                  logStartBanner();
    void                  setupLogging();
    void                  quietForInfoRequest(int argc, char* argv[]);
    void                  disableConsoleLogging();
    void                  explicitShutdown();
    UserState             gatherUserState() const;
    void                  saveUserState(const UserState& state) const;
    void                  shutdownView();
};

/*-----------------------------------------------------------*//**

@class GameMain

@brief Craps Game Top Level class.

Responsibiities:

@li owns Globals classes
@li manages lifetime of Globals
@li initialization and shutdown
@li main thread blocking and signal handling

*/

} // namespace Ctrl

//----------------------------------------------------------------
