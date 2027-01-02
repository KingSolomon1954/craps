//----------------------------------------------------------------
//
// File: DiceScene.cpp
//
//----------------------------------------------------------------

#include <gui/animation/DiceScene.h>
#include <gui/windows/FloatingWindow.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

using namespace Gui;

namespace {

using Mesh   = std::vector<sf::Vertex>;
using Points = std::vector<sf::Vector2f>;

constexpr float pi = std::numbers::pi_v<float>;
constexpr sf::FloatRect scene{{0.0f, FloatingWindow::titleHigh},
                              {DiceScene::size.x, DiceScene::size.y - FloatingWindow::titleHigh}};

//----------------------------------------------------------------
//
// The eye is above and behind the shooter, and looks at the middle of the felt.
//
constexpr float away   = 13.0f;
constexpr float tilt   = 0.72f;                  ///< From straight down
constexpr float length = 1107.0f;                ///< Of the lens, in design units

sf::Vector3f
eye()
{
    return {0.0f, -away * std::sin(tilt), away * std::cos(tilt)};
}

//----------------------------------------------------------------

/// How long 1 is at that place
float
sizeAt(sf::Vector3f point)
{
    const sf::Vector3f d = point - eye();
    return length / (d.y * std::sin(tilt) - d.z * std::cos(tilt));
}

sf::Vector2f
seen(sf::Vector3f point)
{
    const sf::Vector3f d  = point - eye();
    const float        up = d.y * std::cos(tilt) + d.z * std::sin(tilt);
    const float        k  = sizeAt(point);
    return {scene.position.x + scene.size.x * 0.5f + d.x * k,
            scene.position.y + scene.size.y * 0.6f - up * k};
}

//----------------------------------------------------------------

sf::Color
shaded(sf::Color color, float light)
{
    const auto part = [light](std::uint8_t c)
    {
        return static_cast<std::uint8_t>(std::clamp(static_cast<float>(c) * light, 0.0f, 255.0f));
    };
    return {part(color.r), part(color.g), part(color.b), color.a};
}

//----------------------------------------------------------------

/// A shape without dents
void
add(Mesh& mesh, const Points& points, sf::Color color)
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

/// The smallest shape without dents around all of them
Points
around(Points points)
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
drawTableEnd(Canvas& canvas, const TableStyle& style)
{
    canvas.box(scene, style.throwFelt);
    constexpr float wide = 9.0f;
    constexpr float step = 0.6f;
    constexpr int   rows = 4;
    constexpr float wall = DiceThrow::wall;
    Mesh mesh;
    add(mesh, {seen({-wide, wall, 0.0f}), seen({wide, wall, 0.0f}),
               seen({wide, wall, step * rows + 1.0f}), seen({-wide, wall, step * rows + 1.0f})},
        shaded(style.bumper, 0.5f));
    for (float x = -wide; x < wide; x += step)
    {
        for (int row = 0; row < rows; ++row)
        {
            const float z = step * static_cast<float>(row);
            const sf::Vector2f tip = seen({x + step / 2.0f, wall - 0.3f, z + step / 2.0f});
            const std::array<sf::Vector2f, 4> foot
            {
                seen({x, wall, z}), seen({x + step, wall, z}),
                seen({x + step, wall, z + step}), seen({x, wall, z + step})
            };
            constexpr std::array<float, 4> light{0.40f, 0.62f, 1.0f, 0.78f};
            for (std::size_t i = 0; i < foot.size(); ++i)
            {
                add(mesh, {tip, foot[i], foot[(i + 1) % 4]}, shaded(style.bumper, light[i]));
            }
        }
    }
    canvas.mesh(mesh);
    const float y = seen({0.0f, 2.2f, 0.0f}).y;
    canvas.line({{0.0f, y}, {scene.size.x, y}}, 3.0f, sf::Color{225, 232, 240});
}

//----------------------------------------------------------------

/// Softer, paler and farther off the higher the die is
void
addShadow(Mesh& mesh, sf::Vector3f middle)
{
    const float high = std::max(0.0f, middle.z - 0.5f);
    for (int ring = 0; ring < 4; ++ring)
    {
        const float wide = 0.5f * (1.0f + 0.12f * high) * (1.3f - 0.11f * static_cast<float>(ring));
        Points points;
        for (int i = 0; i < 24; ++i)
        {
            const float angle = static_cast<float>(i) * pi / 12.0f;
            points.push_back(seen({middle.x + 0.25f * high + 0.1f + wide * std::cos(angle),
                                   middle.y + 0.12f * high + wide * std::sin(angle), 0.0f}));
        }
        add(mesh, points, {0, 0, 0, static_cast<std::uint8_t>(52.0f / (1.0f + 0.9f * high))});
    }
}

//----------------------------------------------------------------

Points
spotsOf(unsigned face)
{
    Points spots;
    if (face % 2 == 1) spots.push_back({0.0f, 0.0f});
    if (face >= 2)     spots.insert(spots.end(), {{-1.0f, -1.0f}, {1.0f, 1.0f}});
    if (face >= 4)     spots.insert(spots.end(), {{-1.0f, 1.0f}, {1.0f, -1.0f}});
    if (face == 6)     spots.insert(spots.end(), {{-1.0f, 0.0f}, {1.0f, 0.0f}});
    return spots;
}

//----------------------------------------------------------------
//
// The outline is that of eight round corners. On it are the sides that are seen, a little
// smaller, so the edges look round.
//
void
addDie(Mesh& mesh, const TableStyle& style, const DiePose& die)
{
    constexpr float half  = 0.5f;
    constexpr float round = 0.16f;
    Points corners;
    for (unsigned corner = 0; corner < 8; ++corner)
    {
        constexpr float out = half - round;
        const sf::Vector3f at = die.middle +
            die.turn({corner & 1 ? out : -out, corner & 2 ? out : -out, corner & 4 ? out : -out});
        const sf::Vector2f middle = seen(at);
        const float        radius = round * sizeAt(at);
        for (int i = 0; i < 20; ++i)
        {
            const float angle = static_cast<float>(i) * pi / 10.0f;
            corners.push_back(middle + sf::Vector2f{std::cos(angle), std::sin(angle)} * radius);
        }
    }
    add(mesh, around(corners), shaded(style.die.bottom, 0.75f));

    const sf::Vector3f light = sf::Vector3f{-0.35f, -0.45f, 0.82f}.normalized();
    for (unsigned face = 1; face <= 6; ++face)
    {
        const sf::Vector3f flat   = DiceThrow::normal(face);
        const sf::Vector3f across = std::abs(flat.x) > 0.5f ? sf::Vector3f{0.0f, 1.0f, 0.0f}
                                                            : sf::Vector3f{1.0f, 0.0f, 0.0f};
        const sf::Vector3f normal = die.turn(flat);
        const sf::Vector3f right  = die.turn(across);
        const sf::Vector3f up     = die.turn(flat.cross(across));
        const sf::Vector3f middle = die.middle + normal * half;
        if (normal.dot(eye() - middle) <= 0.2f) continue;

        const auto at = [&](float x, float y) { return seen(middle + right * x + up * y); };
        const float bright = 0.5f + 0.55f * std::max(0.0f, normal.dot(light));
        constexpr float side = half - round * 0.75f;
        constexpr float bend = round * 0.8f;
        constexpr std::array<sf::Vector2f, 4> ends{{{1, 1}, {-1, 1}, {-1, -1}, {1, -1}}};
        Points edge;
        for (std::size_t corner = 0; corner < ends.size(); ++corner)
        {
            for (int i = 0; i <= 5; ++i)
            {
                const float angle = (static_cast<float>(corner) +
                                     static_cast<float>(i) / 5.0f) * pi / 2.0f;
                edge.push_back(at(ends[corner].x * (side - bend) + bend * std::cos(angle),
                                  ends[corner].y * (side - bend) + bend * std::sin(angle)));
            }
        }
        add(mesh, edge, shaded(style.die.top, bright * 1.05f));
        for (sf::Vector2f spot : spotsOf(face))
        {
            Points circle;
            for (int i = 0; i < 18; ++i)
            {
                const float angle = static_cast<float>(i) * pi / 9.0f;
                circle.push_back(at(spot.x * 0.25f + 0.095f * std::cos(angle),
                                    spot.y * 0.25f + 0.095f * std::sin(angle)));
            }
            add(mesh, circle, shaded(sf::Color::White, std::min(1.0f, bright + 0.2f)));
        }
    }
}

//----------------------------------------------------------------

void
drawResult(Canvas& canvas, const TableStyle& style, const DiceShow::Result& result)
{
    using Tone = DiceShow::Result::Tone;
    const std::string& words = result.words;
    const Gradient&    color = result.tone == Tone::Good  ? style.win  :
                               result.tone == Tone::Bad   ? style.lose :
                               result.tone == Tone::Point ? style.gold : style.white;
    const TextLook look{Face::TextBold, 44.0f, color};
    const float    wide = std::max(130.0f, canvas.textWidth(words, look) + 56.0f);
    const sf::FloatRect area{{(scene.size.x - wide) / 2.0f, DiceScene::size.y - 96.0f},
                             {wide, 74.0f}};
    canvas.box(area, style.bar, 14.0f);
    canvas.frame(area, style.gold, 3.0f, 14.0f);
    canvas.text(words, {area.getCenter().x, area.position.y + 53.0f}, look);
}

} // namespace

//----------------------------------------------------------------

void
DiceScene::draw(Canvas& canvas, const TableStyle& style, const DiceShow& show)
{
    canvas.clipped(scene, [&](Canvas& inside)
    {
        drawTableEnd(inside, style);
        if (!show.current()) return;
        std::array<DiePose, 2> dice = show.current()->at(show.seconds());
        Mesh mesh;
        for (const DiePose& die : dice) addShadow(mesh, die.middle);
        if (dice[0].middle.y < dice[1].middle.y) std::swap(dice[0], dice[1]);   // Far one first
        for (const DiePose& die : dice) addDie(mesh, style, die);
        inside.mesh(mesh);
        if (show.landed()) drawResult(inside, style, show.result());
    });
}

//----------------------------------------------------------------
