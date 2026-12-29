//----------------------------------------------------------------
//
// File: GuiThread.cpp
//
//----------------------------------------------------------------

#include <gui/core/GuiThread.h>
#include <controller/core/GameEvents.h>
#include <controller/core/Globals.h>
#include <gen/EventManager.h>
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
    thread_ = std::thread(&GuiThread::threadFunc, this, std::move(opened));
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
// The window belongs to this thread from beginning to end.
//
void
GuiThread::threadFunc(std::promise<void> opened)
{
    constexpr sf::Vector2u windowSize{1280u, 720u};
    const     sf::Color    railGreen {4, 44, 28};  // Around the felt

    sf::RenderWindow window(sf::VideoMode(windowSize), Gbl::appNameScreen);
    if (!window.isOpen())
    {
        opened.set_exception(std::make_exception_ptr(
            std::runtime_error("Unable to open a window.")));
        return;
    }
    window.setFramerateLimit(60);
    opened.set_value();

    while (!stopRequested_)
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                Gen::EventManager::instance().publish(Ctrl::ReqTerminate{});
            }
        }
        window.clear(railGreen);
        window.display();
    }
}

//----------------------------------------------------------------
