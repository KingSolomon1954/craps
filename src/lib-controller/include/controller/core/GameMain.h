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
class View;           // fwd
    
class GameMain
{
public:
    /// @name Lifecycle
    /// @{
    GameMain(int argc, char* argv[], View& view);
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
    View&                 view_;
    
    Gen::BuildInfo*       initBuildInfo();
    Ctrl::ConfigManager*  initConfigManager(int argc, char* argv[]);
    Ctrl::EventHandler*   initEventHandler();
    Ctrl::TableManager*   initTableManager();
    Ctrl::PlayerManager*  initPlayerManager();
    
    void                  logStartBanner();
    void                  setupLogging();
    void                  quietForInfoRequest(int argc, char* argv[]);
    void                  disableConsoleLogging();
    void                  explicitShutdown();
    UserState             gatherUserState() const;
    void                  saveUserState(const UserState& state) const;
};

/*-----------------------------------------------------------*//**

@class GameMain

@brief Craps Game Top Level class.

Responsibiities:

@li owns Globals classes
@li manages lifetime of Globals
@li initialization and shutdown
@li starts and stops the View it is given
@li main thread blocking and signal handling

*/

} // namespace Ctrl

//----------------------------------------------------------------
