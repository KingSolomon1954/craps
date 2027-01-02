//----------------------------------------------------------------
//
// File: GuiThread.cpp
//
//----------------------------------------------------------------

#include <gui/core/GuiThread.h>
#include <gui/core/GuiMemory.h>
#include <gui/core/HelpWindow.h>
#include <gui/core/HotKey.h>
#include <gui/core/Requests.h>
#include <gui/core/ScreenFit.h>
#include <gui/core/StatsWindow.h>
#include <gui/draw/Backdrop.h>
#include <gui/draw/Canvas.h>
#include <gui/model/Offers.h>
#include <gui/model/Roster.h>
#include <gui/style/Fonts.h>
#include <gui/table/BetMaker.h>
#include <gui/table/TableScreen.h>
#include <controller/configuration/ConfigManager.h>
#include <controller/core/CrapsReaders.h>
#include <controller/core/GameEvents.h>
#include <controller/core/Globals.h>
#include <controller/core/PlayerManager.h>
#include <controller/core/UndoManager.h>
#include <craps/CrapsTable.h>
#include <gen/EventManager.h>
#include <gen/Logger.h>
#include <SFML/Graphics.hpp>
#include <cstdlib>
#include <optional>
#include <stdexcept>
#include <utility>

using namespace Gui;

//----------------------------------------------------------------

GuiThread::~GuiThread()
{
    shutdown();
}

//----------------------------------------------------------------

void
GuiThread::start()
{
    // SFML ends the process when there is no display, so look first.
    const char* display = std::getenv("DISPLAY");
    if (display == nullptr || *display == '\0')
    {
        throw std::runtime_error("Unable to open a window: no display. "
                                 "The DISPLAY environment variable is not set.");
    }

    std::promise<void> opened;
    std::future<void>  result = opened.get_future();
    const std::filesystem::path shared = Gbl::pConfigMgr->getString(
        Ctrl::ConfigManager::KeyDirsSysShared).value();
    const Dirs dirs{shared / "fonts", shared / "images", Gbl::pConfigMgr->getString(
        Ctrl::ConfigManager::KeyDirsUsrState).value(), Gbl::pConfigMgr->getString(
        Ctrl::ConfigManager::KeyDirsUsrConfig).value()};
    thread_ = std::thread(&GuiThread::threadFunc, this, std::move(opened), dirs);
    result.get();  // Waits, and throws here what went wrong there

    watcher_.start([this]
    {
        const std::string user = Ctrl::CrapsReaders::getUserPlayerId();
        ShownTable copy = copyTable(*Gbl::pTable, user);
        if (Ctrl::PlayerPrefs* prefs = Gbl::pPlayerMgr->getPrefs(user))
        {
            copy.offers = copyOffers(*Gbl::pTable, user,
                                     prefs->lastFill().getLastFills());
            copyAutomation(copy, prefs->quickBets(), prefs->autoOdds());
        }
        copyRoster(copy, Gbl::pPlayerMgr->listPlayers());
        for (const auto& place : Ctrl::CrapsReaders::readTableList())
        {
            copy.tables.push_back({place.tableId, place.tableName, place.shortDescription,
                                   place.tableId == Gbl::pTable->getTableId()});
        }
        copy.buddyFollow = Ctrl::CrapsReaders::readBuddyFollow();
        copy.userId     = user;
        copy.canUndo    = Ctrl::UndoManager::instance().canUndo(user);
        copy.rollFormat = Ctrl::CrapsReaders::readRollHistoryFormat();
        copy.animationSpeed = Ctrl::CrapsReaders::readAnimationSpeed();
        copy.buddyRolls = Ctrl::CrapsReaders::readBuddyRollSettings();
        copy.stats      = stats_.copy();
        return copy;
    });
}

//----------------------------------------------------------------

void
GuiThread::shutdown()
{
    watcher_.stop();  // The model is about to shut down
    stopRequested_ = true;
    if (thread_.joinable()) thread_.join();
}

//----------------------------------------------------------------
//
// What goes wrong before the window is open is passed on to start().
//
void
GuiThread::threadFunc(std::promise<void> opened, const Dirs& dirs)
{
    try
    {
        run(opened, dirs);
    }
    catch (...)
    {
        try
        {
            opened.set_exception(std::current_exception());
        }
        catch (const std::future_error&)  // The game had already started
        {
            LOG_ERROR("The window stopped because of an error.");
            Gen::EventManager::instance().publish(Ctrl::ReqTerminate{});
        }
    }
}

//----------------------------------------------------------------
//
// The window belongs to this thread from beginning to end.
//
void
GuiThread::run(std::promise<void>& opened, const Dirs& dirs)
{
    constexpr sf::Vector2u smallest{1280u, 720u};

    const Fonts       fonts(dirs.fonts);
    const TableScreen table(TableStyle::royalBlue());

    sf::RenderWindow window(sf::VideoMode(smallest), Gbl::appNameScreen,
                            sf::State::Windowed, Backdrop::smoothEdges());
    if (!window.isOpen()) throw std::runtime_error("Unable to open a window.");
    window.setMinimumSize(smallest);
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);
    opened.set_value();

    ShownTable shown;
    Backdrop   backdrop;  // Changes only when the shown table does
    BetMaker   betMaker(table.style());
    const GuiMemory memory = GuiMemory::load(dirs.state);
    betMaker.recall(memory);

    StatsWindow                 statsWindow(fonts, table.style());
    std::optional<StatsSubject> asked;          // For the copies of the table
    statsWindow.recall(memory.statistics);
    HelpWindow helpWindow(fonts, table.style(), dirs.images, dirs.settings);
    helpWindow.recall(memory.help);

    bool       held   = false;  // The countdown, for a menu
    bool       typing = false;  // Before the last key went down

    auto carryOut = [&](const TableAction& action)
    {
        if (action.what == TableAction::What::Bet) countOrder(shown, action.bet);
        betMaker.ordered(action);
        sendRequest(action, shown.userId);
    };

    while (!stopRequested_)
    {
        // From pixels to where that is in the design
        auto place = [&](sf::Vector2i pixel)
        {
            return window.mapPixelToCoords(
                pixel, ScreenFit(TableLayout::screen, window.getSize()).view);
        };
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::KeyPressed>() || event->is<sf::Event::MouseMoved>() ||
                event->is<sf::Event::MouseButtonPressed>()) userActive();
            if (event->is<sf::Event::Closed>())
            {
                carryOut(betMaker.closeGame());
            }
            else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
            {
                // The hot key that opens a window is not typed in it
                typing = betMaker.isTyping();
                if (key->control || key->alt || key->system) continue;
                if (const char hot = hotKey(key->code)) carryOut(betMaker.key(shown, hot));
            }
            else if (const auto* text = event->getIf<sf::Event::TextEntered>())
            {
                if (typing) betMaker.type(text->unicode);
            }
            else if (const auto* moved = event->getIf<sf::Event::MouseMoved>())
            {
                betMaker.moveMouse(place(moved->position));
            }
            else if (event->is<sf::Event::MouseLeft>())
            {
                betMaker.moveMouse(std::nullopt);
            }
            else if (event->is<sf::Event::MouseButtonReleased>() ||
                     event->is<sf::Event::FocusLost>())
            {
                betMaker.release();
            }
            else if (const auto* click = event->getIf<sf::Event::MouseButtonPressed>();
                     click != nullptr)
            {
                const sf::Vector2f point = place(click->position);
                if (click->button == sf::Mouse::Button::Left)
                {
                    carryOut(betMaker.press(shown, point));
                }
                else if (click->button == sf::Mouse::Button::Right)
                {
                    betMaker.pressRight(shown, point);
                }
            }
        }
        std::optional<ShownTable> newer = watcher_.take();
        if (newer && betMaker.holdRoll(shown, *newer)) newer.reset();
        if (!newer) newer = betMaker.takeLanded();
        if (newer)
        {
            // A buddy's wait begins when the result is seen, and at the start of the game
            if (shown.name.empty() || newer->rolls != shown.rolls) readyForRoll();
            betMaker.tableChanged(shown, *newer);
            shown = std::move(*newer);
            backdrop.expire();
            statsWindow.expire();
            helpWindow.expire();
        }
        if (const auto request = betMaker.takeStatistics())
        {
            statsWindow.open(*request, window.getPosition());
        }
        if (const auto page = betMaker.takeHelp())
        {
            helpWindow.open(*page, window.getPosition());
        }
        statsWindow.update(shown);
        helpWindow.update(shown);
        if (statsWindow.subject() != asked)
        {
            asked = statsWindow.subject();
            stats_.ask(asked);
            watcher_.copyAgain();
        }
        if (betMaker.applyFocus(shown)) backdrop.expire();
        // After the table, because a roll takes the notice away
        if (!betMaker.diceInAir())
        {
            if (const auto notice = watcher_.takeNotice()) betMaker.tell(*notice);
        }
        for (const auto& news : watcher_.takeTimer()) betMaker.hear(news);
        if (betMaker.menuOpen() != held)
        {
            held = !held;
            holdCountdown(held);
        }
        window.clear(table.style().background);
        backdrop.draw(window, [&](sf::RenderTarget& target)
        {
            const ScreenFit fit(TableLayout::screen, target.getSize());
            target.setView(fit.view);
            target.clear(table.style().background);
            Canvas canvas(target, fonts, fit.scale);
            table.draw(canvas, shown);
        });
        const ScreenFit fit(TableLayout::screen, window.getSize());
        window.setView(fit.view);
        betMaker.setPixels(fit.scale);
        Canvas canvas(window, fonts, fit.scale);
        betMaker.draw(canvas, shown);
        window.display();
    }

    try
    {
        GuiMemory now  = betMaker.memory();
        now.statistics = statsWindow.place();
        now.help       = helpWindow.place();
        now.save(dirs.state);
    }
    catch (const std::exception& e)  // The game is over all the same
    {
        LOG_ERROR(e.what());
    }
}

//----------------------------------------------------------------
