//----------------------------------------------------------------
//
// File: GuiThread.cpp
//
//----------------------------------------------------------------

#include <gui/core/GuiThread.h>
#include <gui/core/ScreenFit.h>
#include <gui/draw/Backdrop.h>
#include <gui/draw/Canvas.h>
#include <gui/style/Fonts.h>
#include <gui/table/TableScreen.h>
#include <controller/configuration/ConfigManager.h>
#include <controller/core/GameEvents.h>
#include <controller/core/Globals.h>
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
    thread_ = std::thread(&GuiThread::threadFunc, this, std::move(opened),
                          shared / "fonts");
    result.get();  // Waits, and throws here what went wrong there
}

//----------------------------------------------------------------

void
GuiThread::shutdown()
{
    stopRequested_ = true;
    if (thread_.joinable()) thread_.join();
}

//----------------------------------------------------------------
//
// What goes wrong before the window is open is passed on to start().
//
void
GuiThread::threadFunc(std::promise<void> opened, std::filesystem::path fontsDir)
{
    try
    {
        run(opened, fontsDir);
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
GuiThread::run(std::promise<void>& opened, const std::filesystem::path& fontsDir)
{
    constexpr sf::Vector2u smallest{1280u, 720u};

    const Fonts       fonts(fontsDir);
    const TableScreen table(TableStyle::royalBlue());

    sf::RenderWindow window(sf::VideoMode(smallest), Gbl::appNameScreen,
                            sf::State::Windowed, Backdrop::smoothEdges());
    if (!window.isOpen()) throw std::runtime_error("Unable to open a window.");
    window.setMinimumSize(smallest);
    window.setFramerateLimit(60);
    opened.set_value();

    Backdrop backdrop;  // The parts of the table that stay the same

    while (!stopRequested_)
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                Gen::EventManager::instance().publish(Ctrl::ReqTerminate{});
            }
        }
        window.clear(table.style().background);
        backdrop.draw(window, [&](sf::RenderTarget& target)
        {
            const ScreenFit fit(TableLayout::screen, target.getSize());
            target.setView(fit.view);
            target.clear(table.style().background);
            Canvas canvas(target, fonts, fit.scale);
            table.draw(canvas);
        });
        window.display();
    }
}

//----------------------------------------------------------------
