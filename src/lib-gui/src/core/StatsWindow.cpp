//----------------------------------------------------------------
//
// File: StatsWindow.cpp
//
//----------------------------------------------------------------

#include <gui/core/StatsWindow.h>
#include <gui/core/HotKey.h>

using namespace Gui;

//----------------------------------------------------------------

StatsWindow::StatsWindow(const Fonts& fonts, const TableStyle& style)
    : style_(style)
    , window_(fonts, style, "Statistics", {60, 60})
{
}

//----------------------------------------------------------------

void
StatsWindow::open(const StatsRequest& request, sf::Vector2i game)
{
    screen_.show(request.subject);
    if (request.page) screen_.show(*request.page);
    if (window_.open(game)) screen_.moveMouse(std::nullopt);
}

//----------------------------------------------------------------

std::optional<StatsSubject>
StatsWindow::subject() const
{
    if (!window_.isOpen()) return std::nullopt;
    return screen_.subject();
}

//----------------------------------------------------------------

void
StatsWindow::handle(const sf::Event& event, const ShownTable& table)
{
    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        using Key = sf::Keyboard::Key;
        if (key->control || key->alt || key->system) return;
        if (!screen_.picking())
        {
            if (key->code == Key::Left)  screen_.turn(-1);
            if (key->code == Key::Right) screen_.turn(1);
            if (key->code == Key::Up)    screen_.step(table, -1);
            if (key->code == Key::Down)  screen_.step(table, 1);
        }
        const char hot = hotKey(key->code);
        if (hot && !screen_.key(table, hot)) window_.close();
    }
    else if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
    {
        screen_.moveMouse(window_.toDesign(moved->position));
    }
    else if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>())
    {
        if (wheel->wheel == sf::Mouse::Wheel::Vertical) screen_.wheel(wheel->delta);
    }
    else if (event.is<sf::Event::MouseLeft>()) screen_.moveMouse(std::nullopt);
    else if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>();
             click && click->button == sf::Mouse::Button::Left)
    {
        screen_.press(table, window_.toDesign(click->position));
    }
}

//----------------------------------------------------------------

void
StatsWindow::update(const ShownTable& table)
{
    window_.update([&](const sf::Event& event) { handle(event, table); },
                   [&](Canvas& canvas) { screen_.draw(canvas, style_, table); });
}

//----------------------------------------------------------------
