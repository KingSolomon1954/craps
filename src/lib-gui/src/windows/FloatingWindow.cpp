//----------------------------------------------------------------
//
// File: FloatingWindow.cpp
//
//----------------------------------------------------------------

#include <gui/windows/FloatingWindow.h>
#include <gui/table/TableLayout.h>
#include <algorithm>
#include <utility>

using namespace Gui;

//----------------------------------------------------------------

FloatingWindow::FloatingWindow(std::string title, const sf::FloatRect& area)
    : title_(std::move(title))
    , size_(area.size)
    , place_{.corner = area.position}
{
}

//----------------------------------------------------------------

void
FloatingWindow::put(const WindowPlace& place)
{
    place_ = place;
    release();
}

//----------------------------------------------------------------
//
// Whatever the user or a file asks for, it fits on the screen.
//
float
FloatingWindow::scale() const
{
    const sf::Vector2f screen = TableLayout::screen;
    return std::min({std::max(place_.scale, smallest_),
                     screen.x / size_.x, screen.y / size_.y});
}

//----------------------------------------------------------------

sf::FloatRect
FloatingWindow::area() const
{
    return TableLayout::onScreen(place_.corner, size_ * scale());
}

//----------------------------------------------------------------

sf::Vector2f
FloatingWindow::inside(sf::Vector2f point) const
{
    return (point - area().position) / scale();
}

//----------------------------------------------------------------

sf::Vector2f
FloatingWindow::onTable(sf::Vector2f inside) const
{
    return area().position + inside * scale();
}

//----------------------------------------------------------------

sf::FloatRect
FloatingWindow::cross() const
{
    return {onTable({size_.x - 46.0f, 3.0f}),
            sf::Vector2f{36.0f, titleHigh - 6.0f} * scale()};
}

//----------------------------------------------------------------

sf::FloatRect
FloatingWindow::grip() const
{
    constexpr float side = 28.0f;
    return {onTable(size_ - sf::Vector2f{side, side}), sf::Vector2f{side, side} * scale()};
}

//----------------------------------------------------------------

bool
FloatingWindow::press(sf::Vector2f point)
{
    if (!covers(point)) return false;
    const sf::FloatRect all = area();
    if (cross().contains(point)) close();
    else if (grip().contains(point))
    {
        held_   = Held::Grip;
        offset_ = all.position + all.size - point;
        place_.corner = all.position;       // From where it is, not where it was put
    }
    else if (inside(point).y < titleHigh)
    {
        held_   = Held::Title;
        offset_ = all.position - point;
    }
    return true;
}

//----------------------------------------------------------------

void
FloatingWindow::drag(sf::Vector2f point)
{
    if (held_ == Held::Title)
    {
        place_.corner = TableLayout::onScreen(point + offset_, area().size).position;
    }
    else if (held_ == Held::Grip)
    {
        const sf::Vector2f wanted = point + offset_ - place_.corner;
        const sf::Vector2f room   = TableLayout::screen - place_.corner;
        const float        most   = std::min(room.x / size_.x, room.y / size_.y);
        place_.scale = std::min(std::max({wanted.x / size_.x, wanted.y / size_.y,
                                          smallest_}), most);
    }
}

//----------------------------------------------------------------

void
FloatingWindow::draw(Canvas& canvas, const TableStyle& style,
                     std::optional<sf::Vector2f> mouse,
                     const std::function<void(Canvas&)>& contents) const
{
    if (!isOpen()) return;
    const bool onCross = mouse && cross().contains(*mouse);
    const bool onGrip  = held_ == Held::Grip || (mouse && grip().contains(*mouse));

    canvas.inside(area().position, scale(), [&](Canvas& window)
    {
        const sf::FloatRect all{{0.0f, 0.0f}, size_};
        window.box(sf::FloatRect{{8.0f, 10.0f}, size_}, Gradient{sf::Color{0, 0, 0, 110}},
                   12.0f);
        window.box(all, style.bar, 12.0f);

        window.box({{0.0f, 0.0f}, {size_.x, titleHigh}}, style.windowTitle, 12.0f);
        window.box({{0.0f, 20.0f}, {size_.x, titleHigh - 20.0f}},
                   {style.windowTitle.middle, style.windowTitle.bottom});  // Square below
        window.text(title_, {size_.x / 2.0f, 28.0f}, {Face::Heading, 24.0f, style.gold});
        if (onCross)
        {
            window.box({{size_.x - 46.0f, 3.0f}, {36.0f, titleHigh - 6.0f}}, style.rollHot,
                       6.0f);
        }
        window.text("×", {size_.x - 28.0f, 29.0f}, {Face::TextBold, 30.0f, style.white});

        contents(window);
        window.frame(all, style.gold, 4.0f, 12.0f);

        // Dots in the shape of the corner
        for (int row = 0; row < 3; ++row)
        {
            for (int dot = 0; dot <= row; ++dot)
            {
                window.disc(size_ - sf::Vector2f{9.0f + 7.0f * static_cast<float>(dot),
                                                 23.0f - 7.0f * static_cast<float>(row)},
                            2.2f, onGrip ? style.white : style.gold);
            }
        }
    });
}

//----------------------------------------------------------------
