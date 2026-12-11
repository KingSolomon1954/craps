//----------------------------------------------------------------
//
// File: Globals.h
//
//----------------------------------------------------------------

#pragma once

#include <string>

// Globals are in unamed namespace

namespace Gen {
    class BuildInfo;       // fwd    
}

namespace Craps {
    class CrapsTable;      // fwd    
}

namespace Ctrl {
    class ConfigManager;   // fwd    
    class EventHandler;    // fwd    
    class PlayerManager;   // fwd
    class TableManager;    // fwd
}

/// Collection of public global classes
class Gbl
{
public:
    static Gen::BuildInfo*      pBuildInfo;
    static Ctrl::ConfigManager* pConfigMgr;
    static Ctrl::EventHandler*  pEventHandler;
    static Craps::CrapsTable*   pTable;
    static Ctrl::PlayerManager* pPlayerMgr;
    static Ctrl::TableManager*  pTableMgr;

    static const std::string appNameScreen;
    static const std::string appNameExec;
};

//----------------------------------------------------------------
