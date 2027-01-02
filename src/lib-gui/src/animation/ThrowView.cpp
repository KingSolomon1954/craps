//----------------------------------------------------------------
//
// File: ThrowView.cpp
//
//----------------------------------------------------------------

#include <gui/animation/ThrowView.h>
#include <gui/windows/FloatingWindow.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>

using namespace Gui;

namespace {

//----------------------------------------------------------------
//
// The eye is above and behind the shooter, and looks at the middle of the felt.
//
constexpr float away   = 13.0f;
constexpr float tilt   = 0.72f;                  ///< From straight down
constexpr float length = 1107.0f;                ///< Of the lens, in design units

} // namespace

//----------------------------------------------------------------

sf::Vector3f
ThrowView::eye()
{
    return {0.0f, -away * std::sin(tilt), away * std::cos(tilt)};
}

//----------------------------------------------------------------

float
ThrowView::sizeAt(sf::Vector3f point)
{
    const sf::Vector3f d = point - eye();
    return length / (d.y * std::sin(tilt) - d.z * std::cos(tilt));
}

//----------------------------------------------------------------

sf::Vector2f
ThrowView::seen(sf::Vector3f point)
{
    const sf::Vector3f d  = point - eye();
    const float        up = d.y * std::cos(tilt) + d.z * std::sin(tilt);
    const float        k  = sizeAt(point);
    return {scene().position.x + scene().size.x * 0.5f + d.x * k,
            scene().position.y + scene().size.y * 0.6f - up * k};
}

//----------------------------------------------------------------

sf::Color
ThrowView::shaded(sf::Color color, float light)
{
    const auto part = [light](std::uint8_t c)
    {
        return static_cast<std::uint8_t>(std::clamp(static_cast<float>(c) * light, 0.0f, 255.0f));
    };
    return {part(color.r), part(color.g), part(color.b), color.a};
}

//----------------------------------------------------------------

void
ThrowView::add(Mesh& mesh, const Points& points, sf::Color color)
{
    for (std::size_t i = 2; i < points.size(); ++i)
    {
        for (std::size_t corner : {std::size_t{0}, i - 1, i})
        {
            mesh.push_back({points[corner], color, {}});
        }
    }
}

//----------------------------------------------------------------

ThrowView::Points
ThrowView::around(Points points)
{
    std::ranges::sort(points, [](sf::Vector2f a, sf::Vector2f b)
    {
        return a.x != b.x ? a.x < b.x : a.y < b.y;
    });
    Points hull;
    const auto side = [&hull](const auto& all)
    {
        const std::size_t first = hull.size();
        for (sf::Vector2f p : all)
        {
            while (hull.size() > first + 1 &&
                   (hull.back() - hull[hull.size() - 2]).cross(p - hull.back()) <= 0.0f)
            {
                hull.pop_back();
            }
            hull.push_back(p);
        }
        hull.pop_back();
    };
    side(points);
    side(Points(points.rbegin(), points.rend()));
    return hull;
}

//----------------------------------------------------------------

void
ThrowView::addCircle(Points& points, sf::Vector2f middle, float radius, int corners)
{
    const float step = 2.0f * std::numbers::pi_v<float> / static_cast<float>(corners);
    for (int i = 0; i < corners; ++i)
    {
        const float angle = static_cast<float>(i) * step;
        points.push_back(middle + sf::Vector2f{std::cos(angle), std::sin(angle)} * radius);
    }
}

//----------------------------------------------------------------

sf::FloatRect
ThrowView::scene()
{
    return {{0.0f, FloatingWindow::titleHigh}, {size.x, size.y - FloatingWindow::titleHigh}};
}

//----------------------------------------------------------------
