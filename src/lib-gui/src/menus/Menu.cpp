//----------------------------------------------------------------
//
// File: Menu.cpp
//
//----------------------------------------------------------------

#include <gui/menus/Menu.h>
#include <gui/table/TableLayout.h>
#include <algorithm>

using namespace Gui;

namespace {

constexpr float titleHigh = 48.0f;
constexpr float rowHigh   = 32.0f;
constexpr float margin    = 8.0f;

constexpr sf::Color detailInk{172, 190, 232};  ///< Not grey, which is for what is off

} // namespace

//----------------------------------------------------------------

sf::FloatRect
Menu::area(sf::Vector2f corner) const
{
    return TableLayout::onScreen(corner,
        {width, titleHigh + margin + rowHigh * static_cast<float>(items.size())});
}

//----------------------------------------------------------------

sf::FloatRect
Menu::row(sf::Vector2f corner, std::size_t item) const
{
    const sf::Vector2f at = area(corner).position;
    return {{at.x, at.y + titleHigh + rowHigh * static_cast<float>(item)},
            {width, rowHigh}};
}

//----------------------------------------------------------------

std::optional<std::size_t>
Menu::itemAt(sf::Vector2f corner, sf::Vector2f point) const
{
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        if (items[i].key != 0 && row(corner, i).contains(point)) return i;
    }
    return std::nullopt;
}

//----------------------------------------------------------------

std::optional<std::size_t>
Menu::itemFor(char key) const
{
    if (key == 0) return std::nullopt;
    const auto it = std::ranges::find(items, key, &MenuItem::key);
    if (it == items.end()) return std::nullopt;
    return static_cast<std::size_t>(it - items.begin());
}

//----------------------------------------------------------------

void
Menu::draw(Canvas& canvas, const TableStyle& style, sf::Vector2f corner,
           std::optional<sf::Vector2f> mouse) const
{
    const sf::FloatRect all = area(corner);
    canvas.box(sf::FloatRect{all.position + sf::Vector2f{5.0f, 6.0f}, all.size},
               Gradient{sf::Color{0, 0, 0, 110}}, 10.0f);
    canvas.box(all, style.bar, 10.0f);
    canvas.row({{title, style.gold}},
               all.position + sf::Vector2f{16.0f, 33.0f},
               {Face::Heading, 24.0f, style.gold, Align::Left}, width - 32.0f);

    const auto under = mouse ? itemAt(corner, *mouse) : std::nullopt;
    for (std::size_t i = 0; i < items.size(); ++i)
    {
        const MenuItem&     item = items[i];
        const sf::FloatRect line = row(corner, i);
        const auto at = [&](float x) { return line.position + sf::Vector2f{x, 22.0f}; };
        if (item.key == 0)
        {
            canvas.box({line.position + sf::Vector2f{12.0f, 3.0f},
                        {width - 24.0f, 1.5f}}, style.gold);
            canvas.text(item.words, at(16.0f) + sf::Vector2f{0.0f, 3.0f},
                        {Face::TextBold, 18.0f, style.gold, Align::Left});
            continue;
        }
        const bool      on  = item.whyNot.empty();
        const Gradient& ink = on ? style.white : style.off;
        if (on && under == i)
        {
            canvas.box({line.position + sf::Vector2f{6.0f, 1.0f},
                        {width - 12.0f, rowHigh - 2.0f}}, style.hot, 6.0f);
        }
        const std::string key = item.key == MenuItem::escape
            ? "Esc" : std::string(1, item.key);
        canvas.text(key, at(32.0f),
                    {Face::TextBold, 18.0f, on ? style.gold : style.off});
        const TextLook look{Face::Text, 18.0f, ink, Align::Left};
        const float    room = width - 104.0f;
        canvas.row({{item.words, ink}}, at(62.0f), look, room);
        if (!item.detail.empty())
        {
            const float used = canvas.textWidth(item.words, look) + 18.0f;
            canvas.text(canvas.cutToFit(item.detail, look, room - used),
                        at(62.0f + used), {Face::Text, 18.0f, on ? Gradient{detailInk} : style.off,
                         Align::Left});
        }
        if (item.marked)
        {
            canvas.disc(line.position + sf::Vector2f{width - 24.0f, rowHigh / 2.0f},
                        6.0f, style.gold);
        }
    }
    canvas.frame(all, style.gold, 2.5f, 10.0f);
}

//----------------------------------------------------------------
