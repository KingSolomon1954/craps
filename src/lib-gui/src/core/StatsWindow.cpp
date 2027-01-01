//----------------------------------------------------------------
//
// File: StatsWindow.cpp
//
//----------------------------------------------------------------

#include <gui/core/StatsWindow.h>
#include <gui/core/HotKey.h>
#include <gui/core/ScreenFit.h>
#include <gui/draw/Backdrop.h>
#include <gui/draw/Canvas.h>
#include <gui/table/TableLayout.h>
#include <controller/core/Globals.h>
#include <gen/Logger.h>
#include <string>

using namespace Gui;

namespace {

constexpr sf::Vector2u usual{1280u, 720u};
constexpr sf::Vector2u smallest{960u, 540u};   ///< The text can still be read

} // namespace

//----------------------------------------------------------------

StatsWindow::StatsWindow(const Fonts& fonts, const TableStyle& style)
    : fonts_(fonts)
    , style_(style)
{
}

//----------------------------------------------------------------

void
StatsWindow::open(const StatsRequest& request, sf::Vector2i game)
{
    screen_.show(request.subject);
    if (request.page) screen_.show(*request.page);
    stale_ = true;
    if (window_.isOpen())
    {
        window_.requestFocus();
        return;
    }
    screen_.moveMouse(std::nullopt);
    const sf::Vector2u size = place_ ? place_->size : usual;
    window_.create(sf::VideoMode(size), std::string(Gbl::appNameScreen) + " Statistics",
                   sf::State::Windowed, Backdrop::smoothEdges());
    if (!window_.isOpen())
    {
        LOG_ERROR("Unable to open the statistics window.");
        return;
    }
    window_.setMinimumSize(smallest);
    window_.setKeyRepeatEnabled(false);
    window_.setPosition(place_ ? place_->corner : game + sf::Vector2i{60, 60});
}

//----------------------------------------------------------------

std::optional<StatsSubject>
StatsWindow::subject() const
{
    if (!window_.isOpen()) return std::nullopt;
    return screen_.subject();
}

//----------------------------------------------------------------

std::optional<DesktopPlace>
StatsWindow::place() const
{
    if (!window_.isOpen()) return place_;
    return DesktopPlace{window_.getPosition(), window_.getSize()};
}

//----------------------------------------------------------------

void
StatsWindow::close()
{
    place_ = place();
    window_.close();
}

//----------------------------------------------------------------

void
StatsWindow::handle(const sf::Event& event, const ShownTable& table)
{
    const auto point = [this](sf::Vector2i pixel)
    {
        return window_.mapPixelToCoords(
            pixel, ScreenFit(TableLayout::screen, window_.getSize()).view);
    };
    stale_ = true;
    if (event.is<sf::Event::Closed>()) close();
    else if (const auto* key = event.getIf<sf::Event::KeyPressed>())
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
        if (hot && !screen_.key(table, hot)) close();
    }
    else if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
    {
        screen_.moveMouse(point(moved->position));
    }
    else if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>())
    {
        if (wheel->wheel == sf::Mouse::Wheel::Vertical) screen_.wheel(wheel->delta);
    }
    else if (event.is<sf::Event::MouseLeft>()) screen_.moveMouse(std::nullopt);
    else if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>();
             click && click->button == sf::Mouse::Button::Left)
    {
        screen_.press(table, point(click->position));
    }
}

//----------------------------------------------------------------

void
StatsWindow::update(const ShownTable& table)
{
    while (window_.isOpen())
    {
        const std::optional event = window_.pollEvent();
        if (!event) break;
        handle(*event, table);
    }
    if (!window_.isOpen()) return;
    if (stale_ || drawn_.getElapsedTime() > sf::milliseconds(250)) draw(table);
}

//----------------------------------------------------------------

void
StatsWindow::draw(const ShownTable& table)
{
    const ScreenFit fit(TableLayout::screen, window_.getSize());
    window_.clear(style_.background);
    window_.setView(fit.view);
    Canvas canvas(window_, fonts_, fit.scale);
    screen_.draw(canvas, style_, table);
    window_.display();
    stale_ = false;
    drawn_.restart();
}

//----------------------------------------------------------------
