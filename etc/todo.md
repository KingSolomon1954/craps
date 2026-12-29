## TODO

### Need an asset reset tool
- zero stats and other values 
- for table and players

### Need unit test ConfigManagerTest

### Unit Tests for the Operations Helpers.

### Design Doc has unfinished sections at the end

### Put the compiled SFML in the podman image later

### GUI chips need better artwork
- The drawn chips look amateurish next to the rest of the table
- Look at real artwork, and at why emojis show so much detail when so small
- More detail when the window, and so the chips, are larger
- Check that the license of any artwork allows shipping it

## Done

(Done) Makefile builds CUI, GUI or both. UI=cui|gui|both, set-ui-*\
(Done) Separated the CUI from GameMain\
(Done) Add set-gui, set-cui to simplify top level makes\
(Done) GUI snippet program builds, runs on lapttop\
(Done) Added SFML 3 to gcc16-tools container, programs builds ok\
(Done) Upgrade to C++23 and GCC 16.2 plus other tools, new containers\
(Done) Update sphinx container to latest version\
(Done) Move snippets folder out of main/src/snippets\
(Done) Update Readme.md to show new progressive bet area\
(Done) Release build uses BLD_DESCRIBE for code coverage build\
(Done) Buddies Arthur and Paige deliver with sit-outs\
(Done) Added Buddy Automation sit-outs\
(Done) Added Deep Point History feature\
(Done) Refactored RollHistoryLog and PointRollLog into model\
(Done) Remove unused gif. Rename screen shots\
(Done) Added Comeout indicator to Animation window\
(Done) Added Progressive Bets feature\
(Done) Added animated GIF to Readme.me\
(Done) Addressed the TODOs in the code base\
(Done) Updated Readme.md, updated sample screen shots\
(Done) Added stats display for average distance for a bet's decision\
(Done) Improved incomplete Doxygen comments\
(Done) Remove unused UslEvaluateBetFailed\
(Done) PlayerOperations.h needs separators\
(Done) Installation section updated in Readme.md\
(Done) Baselined YAML files, added a file format key\
(Done) Implement a Timed Roll option - not going to implement\
(Done) Wrote install.sh and uninstall.sh\
(Done) Packaging for Release\
(Done) Reorganized lib-controlller directories\
(Done) Refactored StringUtils\
(Done) Refactored StringUtils\
(Done) Merged BuddyAutomationSpec.md into design-doc\
(Done) Filled out user-guide placeholders\
(Done) Implemented Buddy Automation and betting\
(Done) Removed manpage. User-guide overtakes it\
(Done) Implemented basic Help feature. Point to user-guide\
(Done) Migrated cui.txt into design-doc. Delete cui.txt\
(Done) At startup use MessageArea to remind to rename "unnamed" player\
(Done) At startup show the players at the table\
(Done) Welcome msg in MessageArea\
(Done) Statistics screens Tables and Players\
(Done) Integrated app to use WindowMessageArea\
(Done) Implemented WindowMessageArea\
(Done) Refactored OperationManager\
(Done) Updated docs with shared intros and content\
(Done) Updated Readme.md for GitHub consumption\
(Done) Design doc re-organization and contents\
(Done) Completed Switch Table feature\
(Done) Implemented doBetFlags in MenuBetting\
(Done) Implemented AutoOdds capability\
(Done) Implemented newly re-defined QuickBets capability\
(Done) Complete implementation of Undo LastBet workflow\
(Done) Created DeepRollHistory dialog for future integration\
(Done) Implemented Roll History Format and configuration\
(Done) Implemente Animation Speed adjustments and configuration\
(Done) Hold off seeing roll results until after roll animation ends\
(Done) Implemented RemoveBets in MenuBetting\
(Done) Implement PlayerAreaOnePlayer - show bets on screen\
(Done) Create Player prompts for player's short description\
(Done) Update user-guide with Player handling\
(Done) Use colors for net win/loss in WindowPlayerBrief\
(Done) Player operations checkout, create, switch, delete, etc\
(Done) Buddy players leave and join table\
(Done) MenuPlayer implements all player operations\
(Done) Static analysis includes all libraries, fixed SA errors\
(Done) Created MenuPlayer, Improved organization of MenuControl\
(Done) Implement startup from fresh Installation"\
(Done) In User Guide, add new section "Configuration"\
(Done) In User Guide, add new section "Understanding Statistics"\
(Done) New stats feature - track Repeater bets\
(Done) Stats for Place, Lay, Buy, Any7, CandE, Horn\
(Done) Track contract-only amounts separately in BetStats\
(Done) Place bets off on comeout for simulated roles\
(Done) Added new bet Any711\
(Done) Change bet is inferred by makeBet()\
(Done) One bet per spot - prevent multiple same bets same time\
(Done) BetStats - track contract amount and odds amount separately\
(Done) BetStats - improve YAML layout with better organization and hierarchy\
(Done) DialogBetAmount shows min, max bet, and proper multiples for odds\
(Done) TableManager::switchCrapsTable() needs to call EP_SET()\
(Done) Implemented comprehensive Table Rules facility\
(Done) Minimum bets are wrong\
(Done) Added World bet\
(Done) Fix evaluation() processing and various bugs\
(Done) Fix Place bets being removed from table after a win\
(Done) Early illegal bet test - jump to error immediately\
(Done) Place, Buy, Lay  bet odds hints\
(Done) Add LastFill feature\
(Done) LastFills (LastBets) saved to and loaded from the user Player's file\
(Done) Player file I/O moved from Craps::Player to PlayerManager (YamlFile)\
(Done) Table file I/O moved from Craps::CrapsTable to TableManager (YamlFile)\
(Done) LastFill is per player (PlayerPrefs), no longer a singleton\
(Done) AutoFills and QuickBets saved to and loaded from the player's file (PlayerPrefs)\
(Done) Switch player in controller and model (ReqSwitchPlayer, RspSwitchPlayer, UslUserPlayerSwitched)\
(Done) A repeated bet changes the existing bet instead of making a second one (Player::makeOrChangeBet)\
(Done) Add payout hint to DialogBetAmount\
(Done) Fix window width of MenuOddsBet\
(Done) Fix multiple odds bets for same bet and number MenuOddsBet\
(Done) Setting an Odds bet shows as two bets on the table and player brief\
(Done) Fix MenuOddsBet - saw two "Bet::Invalid", CarrierBet init problem?\
(Done) Debug & fix WindowPlayerBrief\
(Done) Added new events to populate WindowPlayerBrief\
(Done) Debug & fix WindowHouseBrief\
(Done) New events needed to populate WindowHouseBrief\
(Done) Complete the first round-trip bet made by the CUI\
(Done) Add DialogConfirm when quitting game tied to operations manager\
(Done) OperationTracker needs correlationId matching\
(Done) OperationTracker (manages interactive lifecycle)\
(Done) Implemented ReqAutoFill and ReqQuickBet\
(Done) Added new event UslQuickBetChanged. Published it\
(Done) Added new event UslAutoFillChanged. Published it\
(Done) Made LineInput processing resuable. New class LineInput\
(Done) Fix DialogAmount line input processing, show cursor\
(Done) Elminated configure() in menus, using CarrierBet instead\
(Done) In CUI, implemented DialogAmount\
(Done) Bring DialogMessage and DialogError into alignment\
(Done) In CUI, implemented DialogError\
(Done) Fix GitHub Actions. Docs are once again built and deployed\
(Done) Update design doc\
(Done) Integrated DialogMessage, added colorized introducers\
(Done) Beefed up ErrorPass and propagate throughout, needs more attention\
(Done) Introduced zeus::expected library\
(Done) Fix invisible MenuControl when child menus are cancelled\
(Done) Added skeleton MenuConfig\
(Done) Fix key handling ScreenCrapsTable (currently forced to ctrl-c to exit)\
(Done) UndoManager implements instance(), remove from Globals\
(Done) Added QuickBets back into compilation\
(Done) Only CrapsTypes define using PlayersId, BetIds, and RecentRolls\
(Done) Fix shared structure between CrapsRaders and AutoFill\
(Done) Implement PlayerAreaAllPlayers::onBetResolved()\
(Done) Refactor PlayerAreaAllPlayers use a table\
(Done) Implement PlayerAreaOnePlayer::onBetResolved()\
(Done) Implement PlayerAreaOnePlayer\
(Done) In CuiThread, separate out the processing into a dispatcher\
(Done) In PlayerBrief area, display player name in his matchingcolor\
(Done) Add shooter colorized name to animation window\
(Done) Fix advanceShooter processing and initalization\
(Done) Implemented onPlayerJoinTable/LeftTable in PlayerAreaAllPlayers\
(Done) PlayerAreaAllPlayers needs implementation for onBetMade() updates\
(Done) Implement Advance shooter event, WindowPlayerBrief updated\
(Done) Re-factor these events: UslBetMade, UslTableResults, UslPlayerResults\
(Done) PlayerAreaAllPlayers implemented\
(Done) Divide WindowPlayerArea into several files\
(Done) Need to display table rules in Title bar\
(Done) Created WindowTitleBar, integrated and works\
(Done) Created WindowRollHistory, integrated and works\
(Done) MenuBetting processes "r" and rolls dice\
(Done) Implement first round-trip events for roll dice event\
(Done) Initial implementation of GameEvents.h\
(Done) Implement Controller::EventHandler skeleton\
(Done) Redesign CUI, lib-controller, lib-craps\
(Done) Fix failing unit-test, lastRollStats\
(Done) Switch to lib-gen EventManager. Eliminate 2 different event managers.\
(Done) First cut geometry management/control over menu placement\
(Done) In CUI, write ConfirmDialog class\
(Done) In CUI, need DialogBase\
(Done) Hook up ScreenCrapsTable::onAttach(MenuBetting)\
(Done) Fix ScreenCrapsTable initial corrupted drawing\
(Done) Add/fix explicit shutdown in GameMain\
(Done) Logger initialization, turn off console logging just before view\
(Done) Fix logger writing to file\
(Done) Logger supports writing to file and console same time\
(Done) Add startup terminal resizing to CUI logic\
(Done) Organize lib-cui into subfolders\
(Done) Add shortCircuit() to MenuOddsBet to skip menu if only one odds bet\
(Done) LayoutCrapsScreen draw all Panel borders and fix-up on behalf of Panels\
(Done) LayoutCrapsScreen made into a static class\
(Done) Fix up NavBar to be a Panel\
(Done) Use single layout class that all Panels reference\
(Done) PaneBase class for Windows attached to full screens\
(Done) EventManager available as a lib-gen class\
(Done) Implement WindowPlayerArea inital drawing and switch one/all player\
(Done) Implement first cut at WindowNavBar \
(Done) Surface base class to implement releaseNcursesResources()\
(Done) ConsoleManager provides pParent surface to form operation change\
(Done) Implemented first dynamic menu MenuOddsBet\
(Done) Implemented first static menu MenuPlaceBet\
(Done) Implement CarrierBet, to pass down menu chain\
(Done) Surface base class to own pWin_\
(Done) Implement ScreenBase, MenuBase, Surface\
(Done) ConsoleManager needs to collect unique surface pointers.\
(Done) ConsoleManager needs a prepareForShutdown() over the collection.\
(Done) ConsoleView -> ConsoleManager\
(Done) ScreenTableCraps to use its own pWin_, not stdscr\
(Done) Implement initial ScreenCrapsTable draw window\
(Done) Change API for controller events (emitters, handlers, readers)\
(Done) Switch to unique_ptr for event loop ovnership\
(Done) ConsoleView delegates to ViewEventEmitter\
(Done) ConsoleView inherits from ViewInterface\
(Done) Implement controller events infrastructure, emitters, handlers, reader\
(Done) Modify lifetime model for menus, use instance() accessor\
(Done) Design menu hierarchy\
(Done) Undo capability, UndoManager class, UndoBet classes\
(Done) Build up CrapsInterface for UI interaction\
(Done) Populate CrapsInterface, organized around players, bets, table\
(Done) Write unit test MultiLayerConfigTest\
(Done) load Player choices by reading dir\
(Done) Load config.yaml with arrays into multi-layer config\
(Done) Switch to use file names to load, instead of TableId or PlayerId\
(Done) Implement PlayerManifest\
(Done) Fix Player startup/init\
(Done) Load n Players on startup/init\
(Done) Load Player from yaml file\
(Done) Save Player to yaml file\
(Done) stats PlayerStats\
(Done) Player::leaveTable(), refund on leave\
(Done) Create initial unit-test for Player\
(Done) Eliminate lib-controller from lib-craps\
(Done) Move EventManager inside of CrapsTable.cpp - went a different way\
(Done) Add accessor for BankStats from CrapsTable\
(Done) Eliminate PlayerManager from CrapsTable.cpp\
(Done) Eliminate ConfigManager from CrapsTable.cpp\
(Done) CrapsTable unit test relies on a working Player - maybe mock Player\
(Done) Need unit test for bank refills\
(Done) Fix sessionStartBalance to continue session to session\
(Done) Redesign bankStats to fall under Bank class\
(Done) maxFieldBet_ and friends need to read/write YAML()\
(Done) Not needed - make a static CrapsBet function that creates a shared_ptr\
(Done) Move testRollDice() under -DUNIT_TEST flag\
(Done) Update CrapBet unit-test, for any bet and setOdds exceeding table limit\
(Done) Need to add DontPlace bets to the game - abandoned\
(Done) Buy bets and Lay bets have wrong payouts - need updating\
(Done) Money calculation uses multiples and pays 1:1 odds on leftover\
(Done) Allow odds bets less than contract bet - pay even money\
(Done) Design change, CrapsTable accepts CrapsBets. eliminate CrapsBetIntfc\
(Done) change changeOddsAmount() -> setOddsAmount()\
(Done) change changeContractAmount() -> setContractAmount()\
(Done) Rules for CrapsTables (10x odds, limits, automation)\
(Done) Load Table from yaml file (CrapsTable.cpp)\
(Done) Save Table from yaml file (CrapsTable.cpp)\
(Done) tables.yaml manifest\
(Done) eliminate TableId or TableName, not both\
(Done) single CrapsTable yaml file, includes stats\
(Done) stats CrapsTable returns Session summaries\
(Done) unit test for SessionHistory class\
(Done) Cap SessionHistory to a max number. Roll out oldest.\
(Done) change TableStats::lastSessionDate --> sessionDate (better yet eliminate)\
(Done) CrapsTable creates Session summaries\
(Done) Create session history class\
(Done) TableStats saves/loads bank/money\
(Done) TableStats add lastSessionDate, lastSessionDuration, maxSessionDuration\
(Done) Timepoint gets duration with days conversions, needed by YAML files\
(Done) Able to read/load from config.yaml\
(Done) Added Debug macros, beefed up logging\
(Done) Added logging class\
(Done) TableStats reads, modifies, writes alltime stats\
(Done) Starting tableId comes from config file\
(Done) TableStats serializes, deserializes\
(Done) TableStats implemented TableStats::merge(sessionStats)\
(Done) TableStats unit test add tests for betting stats\
(Done) TableStats signature recordWin takes a reference not a pointer\
(Done) CrapsTable returns TableStats\
(Done) TableStats unit test add tests for dice rolls\
(Done) TableStats needs fencing around recordWin/Lose/Keep rolls\
(Done) TableStats implement "n" back dice roll history\
(Done) TableStats needs refactoring of recordWin/Lose/Keep rolls\
(Done) stats TableStats switch to recordWin(), recordLose(), recordKeep()\
(Done) stats design\
(Done) stats implementation\
(Done) Update Shooter stats \
(Done) TimerManager compiles\
(Done) Unit test for TimerManager\
(Done) Eliminate GameControllerIntfc in favor of Events and EventLoop\
(Done) Implement minimal game loop\
(Done) Add getBool() to MultiLayerManager

