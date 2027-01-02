//----------------------------------------------------------------
//
// File: RollButton.cpp
//
//----------------------------------------------------------------

#include <gui/table/RollButton.h>
#include <cmath>

using namespace Gui;

namespace {

constexpr float corner = 16.0f;

} // namespace

//----------------------------------------------------------------

sf::FloatRect
Gui::rollButton()
{
    return {{1602.0f, 989.0f}, {300.0f, 82.0f}};
}

//----------------------------------------------------------------

sf::FloatRect
Gui::pauseButton()
{
    return {{1530.0f, 995.0f}, {58.0f, 70.0f}};
}

//----------------------------------------------------------------
//
// With a countdown, the part of the button that has its usual red gets shorter.
//
void
Gui::drawRollButton(Canvas& canvas, const TableStyle& style, const RollFace& face, bool lit)
{
    const sf::FloatRect area   = rollButton();
    const sf::Vector2f  middle = area.getCenter();
    const Gradient      red    = lit ? style.rollHot : style.roll;
    if (face.rolling || face.who.empty())
    {
        canvas.box(area, face.rolling ? style.rollDim : red, corner);
        canvas.frame(area, face.rolling ? style.off : style.gold, 5.0f, corner);
        canvas.text(face.rolling ? "ROLLING" : "ROLL DICE", middle + sf::Vector2f{0.0f, 13.0f},
                    {Face::Heading, 36.0f, face.rolling ? style.off : style.gold});
        return;
    }
    canvas.box(area, style.rollDim, corner);
    canvas.clipped({area.position, {area.size.x * face.part, area.size.y}}, [&](Canvas& left)
    {
        left.box(area, red, corner);
    });
    canvas.frame(area, style.gold, 5.0f, corner);
    canvas.text("ROLL DICE", middle + sf::Vector2f{0.0f, 1.0f},
                {Face::Heading, 32.0f, style.gold});

    const TextLook    look{Face::TextBold, 20.0f, style.white};
    const std::string when = " in " + std::to_string(std::lround(std::ceil(face.seconds))) +
                             " s" + (face.paused ? " (paused)" : "");
    const float       room = area.size.x - 36.0f - canvas.textWidth(when, look);
    canvas.text(canvas.cutToFit(face.who, look, room) + when,
                middle + sf::Vector2f{0.0f, 27.0f}, look);
}

//----------------------------------------------------------------

void
Gui::drawPauseButton(Canvas& canvas, const TableStyle& style, bool paused, bool lit)
{
    const sf::FloatRect area   = pauseButton();
    const sf::Vector2f  middle = area.getCenter();
    canvas.box(area, lit ? style.hot : style.feltTitle, 10.0f);
    canvas.frame(area, style.gold, 2.0f, 10.0f);
    if (paused)
    {
        const sf::Color gold = style.gold.middle;
        canvas.mesh({{middle + sf::Vector2f{-10.0f, -15.0f}, gold, {}},
                     {middle + sf::Vector2f{ 14.0f,   0.0f}, gold, {}},
                     {middle + sf::Vector2f{-10.0f,  15.0f}, gold, {}}});
        return;
    }
    for (float x : {-11.0f, 3.0f})
    {
        canvas.box({middle + sf::Vector2f{x, -14.0f}, {8.0f, 28.0f}}, style.gold, 2.0f);
    }
}

//----------------------------------------------------------------
