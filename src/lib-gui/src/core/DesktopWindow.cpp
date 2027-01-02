//----------------------------------------------------------------
//
// File: DesktopWindow.cpp
//
//----------------------------------------------------------------

#include <gui/core/DesktopWindow.h>
#include <gui/core/Requests.h>
#include <gui/core/ScreenFit.h>
#include <gui/draw/Backdrop.h>
#include <gui/table/TableLayout.h>
#include <controller/core/Globals.h>
#include <gen/Logger.h>
#include <utility>

using namespace Gui;

namespace {

constexpr sf::Vector2u usual{1280u, 720u};
constexpr sf::Vector2u smallest{960u, 540u};   ///< The text can still be read

} // namespace

//----------------------------------------------------------------

DesktopWindow::DesktopWindow(const Fonts& fonts, const TableStyle& style, std::string title,
                             sf::Vector2i offset)
    : fonts_(fonts)
    , style_(style)
    , title_(std::move(title))
    , offset_(offset)
{
}

//----------------------------------------------------------------

bool
DesktopWindow::open(sf::Vector2i game)
{
    stale_ = true;
    if (window_.isOpen())
    {
        window_.requestFocus();
        return false;
    }
    const sf::Vector2u size = place_ ? place_->size : usual;
    window_.create(sf::VideoMode(size), std::string(Gbl::appNameScreen) + " " + title_,
                   sf::State::Windowed, Backdrop::smoothEdges());
    if (!window_.isOpen())
    {
        LOG_ERROR("Unable to open the window " + title_ + ".");
        return false;
    }
    window_.setMinimumSize(smallest);
    window_.setKeyRepeatEnabled(false);
    window_.setPosition(place_ ? place_->corner : game + offset_);
    return true;
}

//----------------------------------------------------------------

std::optional<DesktopPlace>
DesktopWindow::place() const
{
    if (!window_.isOpen()) return place_;
    return DesktopPlace{window_.getPosition(), window_.getSize()};
}

//----------------------------------------------------------------

void
DesktopWindow::close()
{
    place_ = place();
    window_.close();
}

//----------------------------------------------------------------

sf::Vector2f
DesktopWindow::toDesign(sf::Vector2i pixel) const
{
    return window_.mapPixelToCoords(
        pixel, ScreenFit(TableLayout::screen, window_.getSize()).view);
}

//----------------------------------------------------------------

void
DesktopWindow::update(const std::function<void(const sf::Event&)>& handle,
                      const std::function<void(Canvas&)>& draw)
{
    while (window_.isOpen())
    {
        const std::optional event = window_.pollEvent();
        if (!event) break;
        stale_ = true;
        if (event->is<sf::Event::Closed>()) close();
        else
        {
            if (event->is<sf::Event::KeyPressed>() || event->is<sf::Event::MouseMoved>() ||
                event->is<sf::Event::MouseButtonPressed>()) userActive();
            handle(*event);
        }
    }
    if (!window_.isOpen()) return;
    if (!stale_ && drawn_.getElapsedTime() <= sf::milliseconds(250)) return;

    const ScreenFit fit(TableLayout::screen, window_.getSize());
    window_.clear(style_.background);
    window_.setView(fit.view);
    Canvas canvas(window_, fonts_, fit.scale);
    draw(canvas);
    window_.display();
    stale_ = false;
    drawn_.restart();
}

//----------------------------------------------------------------
