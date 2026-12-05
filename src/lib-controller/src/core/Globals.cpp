//----------------------------------------------------------------
//
// File: Globals.cpp
//
//----------------------------------------------------------------

#include <controller/core/Globals.h>
#include <controller/configuration/ConfigManager.h>
#include <controller/core/EventHandler.h>
#include <controller/core/PlayerManager.h>
#include <controller/core/TableManager.h>
#include <controller/core/UndoManager.h>
#include <craps/CrapsTable.h>
#include <gen/BuildInfo.h>
#include <gen/EventManager.h>

Gen::BuildInfo*        Gbl::pBuildInfo   = nullptr;
Ctrl::ConfigManager*   Gbl::pConfigMgr    = nullptr;
Ctrl::EventHandler*    Gbl::pEventHandler = nullptr;
Craps::CrapsTable*     Gbl::pTable        = nullptr;
Ctrl::TableManager*    Gbl::pTableMgr     = nullptr;
Ctrl::PlayerManager*   Gbl::pPlayerMgr    = nullptr;

const std::string Gbl::appNameScreen = "Royal Craps";
const std::string Gbl::appNameExec   = "royalcraps";

//----------------------------------------------------------------

