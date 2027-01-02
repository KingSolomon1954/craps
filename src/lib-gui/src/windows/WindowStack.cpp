//----------------------------------------------------------------
//
// File: WindowStack.cpp
//
//----------------------------------------------------------------

#include <gui/windows/WindowStack.h>
#include <algorithm>
#include <numeric>
#include <ranges>
#include <utility>

using namespace Gui;

//----------------------------------------------------------------

WindowStack::WindowStack(std::vector<FloatingWindow> windows)
    : windows_(std::move(windows))
    , order_(windows_.size())
{
    std::iota(order_.begin(), order_.end(), std::size_t{0});
}

//----------------------------------------------------------------

void
WindowStack::raise(std::size_t which)
{
    const auto it = std::ranges::find(order_, which);
    std::rotate(it, it + 1, order_.end());
}

//----------------------------------------------------------------
//
// By a window in front of it, all of it or a part.
//
bool
WindowStack::isCovered(std::size_t which) const
{
    const sf::FloatRect area = windows_[which].area();
    return std::any_of(std::ranges::find(order_, which) + 1, order_.end(),
                       [&](std::size_t other)
    {
        return windows_[other].isOpen() &&
               windows_[other].area().findIntersection(area).has_value();
    });
}

//----------------------------------------------------------------

void
WindowStack::toggle(std::size_t which)
{
    if (!windows_[which].isOpen() || !isCovered(which)) windows_[which].toggle();
    if (windows_[which].isOpen()) raise(which);
}

//----------------------------------------------------------------

void
WindowStack::open(std::size_t which, const std::string& title)
{
    if (!windows_[which].isOpen()) windows_[which].open();    // Or the user is moving it
    windows_[which].rename(title);
    raise(which);
}

//----------------------------------------------------------------

void
WindowStack::closeFront()
{
    if (const auto which = front()) windows_[*which].close();
}

//----------------------------------------------------------------

void
WindowStack::setSmallest(float scale)
{
    for (FloatingWindow& window : windows_) window.setSmallest(scale);
}

//----------------------------------------------------------------

std::optional<std::size_t>
WindowStack::press(sf::Vector2f point)
{
    const auto which = under(point);
    if (!which) return std::nullopt;
    raise(*which);
    (void) windows_[*which].press(point);
    return which;
}

//----------------------------------------------------------------

void
WindowStack::drag(sf::Vector2f point)
{
    for (FloatingWindow& window : windows_) window.drag(point);  // Only the held one moves
}

//----------------------------------------------------------------

void
WindowStack::release()
{
    for (FloatingWindow& window : windows_) window.release();
}

//----------------------------------------------------------------

std::optional<std::size_t>
WindowStack::under(sf::Vector2f point) const
{
    for (std::size_t which : order_ | std::views::reverse)
    {
        if (windows_[which].covers(point)) return which;
    }
    return std::nullopt;
}

//----------------------------------------------------------------

std::optional<std::size_t>
WindowStack::front() const
{
    for (std::size_t which : order_ | std::views::reverse)
    {
        if (windows_[which].isOpen()) return which;
    }
    return std::nullopt;
}

//----------------------------------------------------------------

bool
WindowStack::isHeld() const
{
    return std::ranges::any_of(windows_, &FloatingWindow::isHeld);
}

//----------------------------------------------------------------

void
WindowStack::draw(Canvas& canvas, const TableStyle& style,
                  std::optional<sf::Vector2f> mouse,
                  const std::function<void(Canvas&, std::size_t)>& contents) const
{
    const auto top = mouse ? under(*mouse) : std::nullopt;
    for (std::size_t which : order_)
    {
        windows_[which].draw(canvas, style, top == which ? mouse : std::nullopt,
                             [&](Canvas& inside) { contents(inside, which); });
    }
}

//----------------------------------------------------------------
