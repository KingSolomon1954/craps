//----------------------------------------------------------------
//
// File: FloatingWindow.cpp
//
//----------------------------------------------------------------

#include <gui/windows/FloatingWindow.h>
#include <gui/table/TableLayout.h>
#include <utility>

using namespace Gui;

//----------------------------------------------------------------

FloatingWindow::FloatingWindow(std::string title, const sf::FloatRect& area)
    : title_(std::move(title))
    , area_(area)
{
}

//----------------------------------------------------------------

sf::FloatRect
FloatingWindow::cross() const
{
    return {{area_.position.x + area_.size.x - 46.0f, area_.position.y + 3.0f},
            {36.0f, titleHigh - 6.0f}};
}

//----------------------------------------------------------------

bool
FloatingWindow::press(sf::Vector2f point)
{
    if (!covers(point)) return false;
    if (cross().contains(point))           close();
    else if (inside(point).y < titleHigh)  grip_ = inside(point);
    return true;
}

//----------------------------------------------------------------

void
FloatingWindow::drag(sf::Vector2f point)
{
    if (grip_) area_ = TableLayout::onScreen(point - *grip_, area_.size);
}

//----------------------------------------------------------------

void
FloatingWindow::draw(Canvas& canvas, const TableStyle& style,
                     std::optional<sf::Vector2f> mouse,
                     const std::function<void(Canvas&)>& contents) const
{
    if (!isOpen_) return;
    canvas.box(sf::FloatRect{area_.position + sf::Vector2f{8.0f, 10.0f}, area_.size},
               Gradient{sf::Color{0, 0, 0, 110}}, 12.0f);
    canvas.box(area_, style.bar, 12.0f);

    const sf::FloatRect bar{area_.position, {area_.size.x, titleHigh}};
    canvas.box(bar, style.windowTitle, 12.0f);
    canvas.box({{bar.position.x, bar.position.y + 20.0f}, {bar.size.x, 20.0f}},
               {style.windowTitle.middle, style.windowTitle.bottom});  // Square below
    canvas.text(title_, {bar.getCenter().x, bar.position.y + 28.0f},
                {Face::Heading, 24.0f, style.gold});

    const sf::FloatRect corner = cross();
    if (mouse && corner.contains(*mouse)) canvas.box(corner, style.rollHot, 6.0f);
    canvas.text("×", corner.getCenter() + sf::Vector2f{0.0f, 9.0f},
                {Face::TextBold, 30.0f, style.white});

    canvas.inside(area_.position, 1.0f, contents);
    canvas.frame(area_, style.gold, 4.0f, 12.0f);
}

//----------------------------------------------------------------
