//----------------------------------------------------------------
//
// File: HandDrawing.cpp
//
//----------------------------------------------------------------

#include <gui/animation/HandDrawing.h>
#include <gui/style/Gradient.h>
#include <algorithm>
#include <cmath>
#include <numbers>
#include <span>
#include <vector>

using namespace Gui;
using namespace Gui::ThrowView;

namespace {

constexpr float outline = 1.7f;              ///< Its width, in design units
constexpr int   corners = 24;                ///< Of a round end
constexpr int   layers  = 9;                 ///< Of shade

using Balls = std::span<const Ball>;
using Tones = std::array<sf::Color, 4>;      ///< From the outline to the brightest

//----------------------------------------------------------------

Tones
tonesOf(SkinTone skin)
{
    switch (skin)
    {
        case SkinTone::Light:
            return {{{92, 52, 38}, {168, 106, 78}, {226, 166, 132}, {246, 200, 170}}};
        case SkinTone::Dark:
            return {{{48, 26, 18}, {96, 58, 40}, {146, 94, 66}, {180, 124, 92}}};
        default:
            return {{{80, 46, 26}, {150, 98, 62}, {204, 148, 104}, {230, 182, 138}}};
    }
}

//----------------------------------------------------------------

/// 0 is the darkest
sf::Color
tone(const Tones& tones, float light)
{
    const float       place = std::clamp(light, 0.0f, 0.9999f) * 3.0f;
    const std::size_t from  = static_cast<std::size_t>(place);
    return mix(tones[from], tones[from + 1], place - static_cast<float>(from));
}

//----------------------------------------------------------------

float
farOff(sf::Vector3f point)
{
    return (point - eye()).length();
}

//----------------------------------------------------------------

/// A little less of the shape for each layer, and a little more to the light
void
addLayer(Mesh& mesh, Balls balls, float part, sf::Color color)
{
    Points points;
    for (const Ball& ball : balls)
    {
        const float        radius = ball.radius * sizeAt(ball.middle);
        const sf::Vector2f toLight{-0.30f * radius * part, -0.34f * radius * part};
        addCircle(points, seen(ball.middle) + toLight, radius * (1.0f - 0.8f * part), corners);
    }
    add(mesh, around(std::move(points)), color);
}

//----------------------------------------------------------------

void
addOutline(Mesh& mesh, Balls balls, sf::Color color)
{
    Points points;
    for (const Ball& ball : balls)
    {
        addCircle(points, seen(ball.middle), ball.radius * sizeAt(ball.middle) + outline, corners);
    }
    add(mesh, around(std::move(points)), color);
}

//----------------------------------------------------------------

void
addBlob(Mesh& mesh, Balls balls, const Tones& tones, float darkest, float brightest)
{
    for (int layer = 0; layer < layers; ++layer)
    {
        const float part = static_cast<float>(layer) / static_cast<float>(layers - 1);
        addLayer(mesh, balls, part,
                 tone(tones, darkest + (brightest - darkest) * std::pow(part, 0.8f)));
    }
}

//----------------------------------------------------------------

/// A flat ellipse in space
void
addSpot(Mesh& mesh, sf::Vector3f middle, sf::Vector3f along, sf::Vector3f across, sf::Color color)
{
    Points points;
    for (int i = 0; i < 20; ++i)
    {
        const float angle = static_cast<float>(i) * std::numbers::pi_v<float> / 10.0f;
        points.push_back(seen(middle + along * std::cos(angle) + across * std::sin(angle)));
    }
    add(mesh, around(std::move(points)), color);
}

//----------------------------------------------------------------

void
addLine(Mesh& mesh, const HandShape& hand, std::span<const sf::Vector3f> places, sf::Color color)
{
    constexpr float half = 0.9f;
    for (std::size_t i = 1; i < places.size(); ++i)
    {
        const sf::Vector2f from = seen(hand.at(places[i - 1]));
        const sf::Vector2f to   = seen(hand.at(places[i]));
        if ((to - from).lengthSquared() < 0.01f) continue;
        const sf::Vector2f side = (to - from).normalized().perpendicular() * half;
        add(mesh, {from + side, to + side, to - side, from - side}, color);
    }
}

//----------------------------------------------------------------
//
// The bones are drawn together, layer by layer, so the joints do not show.
//
void
addFinger(Mesh& mesh, const HandShape::Finger& finger, const Tones& tones)
{
    std::array<Balls, 3> bones;
    for (std::size_t i = 0; i < bones.size(); ++i) bones[i] = Balls(finger.joints).subspan(i, 2);
    for (Balls bone : bones) addOutline(mesh, bone, tones[0]);
    std::ranges::sort(bones, std::greater{}, [](Balls bone)
    {
        return farOff((bone[0].middle + bone[1].middle) * 0.5f);
    });
    for (int layer = 0; layer < layers; ++layer)
    {
        const float part = static_cast<float>(layer) / static_cast<float>(layers - 1);
        for (Balls bone : bones)
        {
            addLayer(mesh, bone, part, tone(tones, 0.25f + 0.72f * std::pow(part, 0.8f)));
        }
    }

    // The nail, when it can be seen
    const Ball&        tip    = finger.joints[3];
    const sf::Vector3f along  = (tip.middle - finger.joints[2].middle).normalized();
    const sf::Vector3f flat   = finger.nail - along * finger.nail.dot(along);
    if (flat.lengthSquared() < 0.001f) return;
    const sf::Vector3f out    = flat.normalized();
    const sf::Vector3f middle = tip.middle - along * 0.06f + out * (tip.radius * 0.9f);
    if (out.dot((eye() - middle).normalized()) < 0.12f) return;
    const sf::Vector3f across = along.cross(out);
    addSpot(mesh, middle, along * (tip.radius * 0.90f), across * (tip.radius * 0.71f),
            tone(tones, 0.55f));
    addSpot(mesh, middle, along * (tip.radius * 0.78f), across * (tip.radius * 0.60f),
            mix(tone(tones, 1.0f), {255, 214, 206}, 0.4f));
}

//----------------------------------------------------------------

constexpr std::array<sf::Vector3f, 4> knuckles
{{
    {-0.98f, 2.35f, 0.0f}, {-0.32f, 2.55f, 0.05f}, {0.34f, 2.45f, 0.03f}, {0.95f, 2.15f, -0.03f}
}};

/// Wrinkles over straight fingers, bumps over bent ones, and the sinews
void
addBack(Mesh& mesh, const HandShape& hand, const Tones& tones)
{
    addBlob(mesh, hand.palm, tones, 0.74f, 0.9f);
    const sf::Vector3f across = hand.turn({HandShape::scale, 0.0f, 0.0f});
    const sf::Vector3f along  = hand.turn({0.0f, HandShape::scale, 0.0f});
    for (std::size_t i = 0; i < knuckles.size(); ++i)
    {
        const sf::Vector3f k = knuckles[i];
        if (hand.fingers[i].straight)
        {
            for (float y : {-0.05f, 0.1f})
            {
                const std::array<sf::Vector3f, 3> wrinkle
                {{
                    {k.x - 0.13f, k.y + y - 0.03f, k.z + 0.42f}, {k.x, k.y + y, k.z + 0.42f},
                    {k.x + 0.13f, k.y + y - 0.03f, k.z + 0.42f}
                }};
                addLine(mesh, hand, wrinkle, tone(tones, 0.66f));
            }
        }
        else for (int ring = 0; ring < 4; ++ring)
        {
            const float less = static_cast<float>(ring);
            addSpot(mesh, hand.at({k.x, k.y - 0.02f, k.z + 0.38f}), across * (0.24f - 0.05f * less),
                    along * (0.17f - 0.035f * less), tone(tones, 0.92f + 0.02f * less));
        }
        const std::array<sf::Vector3f, 2> sinew
        {{
            {k.x * 0.88f, k.y - 0.45f, 0.44f}, {k.x * 0.6f, k.y - 1.15f, 0.47f}
        }};
        addLine(mesh, hand, sinew, tone(tones, 0.80f));
    }
}

//----------------------------------------------------------------

/// The ball of the thumb, which joins it to the palm, and the lines
void
addInside(Mesh& mesh, const HandShape& hand, const Tones& tones)
{
    addBlob(mesh, hand.palm, tones, 0.74f, 0.9f);
    const HandShape::Finger& thumb = hand.fingers.back();
    const std::array<Ball, 3> ball
    {{
        {hand.at({-0.42f, 0.45f, -0.10f}), 0.50f * HandShape::scale},
        {hand.at({-0.55f, 1.05f, -0.12f}), 0.44f * HandShape::scale},
        {thumb.joints[0].middle + (thumb.joints[1].middle - thumb.joints[0].middle) * 0.45f,
         thumb.joints[1].radius * 1.02f}
    }};
    addBlob(mesh, ball, tones, 0.70f, 0.93f);
    constexpr float z = -0.47f;
    constexpr std::array<std::array<sf::Vector3f, 4>, 3> lines
    {{
        {{{-0.95f, 1.75f, z}, {-0.40f, 1.60f, z}, { 0.10f, 1.75f, z}, { 0.90f, 2.00f, z}}},
        {{{-1.00f, 1.55f, z}, {-0.30f, 1.25f, z}, { 0.30f, 1.10f, z}, { 1.00f, 1.20f, z}}},
        {{{-0.90f, 1.65f, z}, {-0.35f, 1.10f, z}, {-0.15f, 0.50f, z}, {-0.15f, 0.10f, z}}}
    }};
    for (const auto& line : lines) addLine(mesh, hand, line, tone(tones, 0.55f));
}

//----------------------------------------------------------------

sf::Vector3f
middleOf(const HandShape& hand)
{
    sf::Vector3f sum;
    for (const Ball& ball : hand.palm) sum += ball.middle;
    return sum / static_cast<float>(hand.palm.size());
}

} // namespace

//----------------------------------------------------------------

void
HandDrawing::addShadow(Mesh& mesh, const HandShape& hand)
{
    // Farther off the higher the part is, as with the dice
    const auto addPart = [&mesh](Balls balls)
    {
        for (float wide : {1.15f, 0.9f})
        {
            Points points;
            for (const Ball& ball : balls)
            {
                const float        high = std::max(0.0f, ball.middle.z);
                const sf::Vector3f at{ball.middle.x + 0.25f * high + 0.1f,
                                      ball.middle.y + 0.12f * high, 0.0f};
                addCircle(points, seen(at), ball.radius * sizeAt(at) * wide, corners);
            }
            ThrowView::add(mesh, around(std::move(points)), {0, 0, 0, 46});
        }
    };
    addPart(hand.palm);
    addPart(hand.arm);
    for (const HandShape::Finger& finger : hand.fingers) addPart(finger.joints);
}

//----------------------------------------------------------------

void
HandDrawing::add(Mesh& mesh, const HandShape& hand, SkinTone skin, sf::Color sleeve,
                 const std::array<sf::Vector3f, 2>& dice, bool held,
                 const std::function<void(std::size_t)>& drawDie)
{
    struct Part
    {
        float                 far;
        std::function<void()> draw;
    };
    std::vector<Part>  parts;
    const Tones        tones  = tonesOf(skin);
    const sf::Vector3f middle = middleOf(hand);
    const float        far    = farOff(middle);
    const float        facing = hand.turn({0.0f, 0.0f, 1.0f}).dot((eye() - middle).normalized());
    const bool         back   = facing > 0.0f;            // Its back is seen

    parts.push_back({far + 0.002f, [&]
    {
        addOutline(mesh, hand.wrist, tones[0]);
        addOutline(mesh, hand.palm, tones[0]);
        addBlob(mesh, hand.wrist, tones, 0.35f, 0.85f);
        addBlob(mesh, hand.palm, tones, 0.28f, 0.9f);
    }});
    // Straight fingers begin under the skin of the hand, and the thumb does on the inside
    for (std::size_t i = 0; i < hand.fingers.size(); ++i)
    {
        const HandShape::Finger& finger = hand.fingers[i];
        const auto& joints = finger.joints;
        const float own = farOff((joints[1].middle + joints[2].middle + joints[3].middle) / 3.0f);
        const bool  under = finger.straight || (!back && i + 1 == hand.fingers.size());
        parts.push_back({under ? far + 0.001f : own,
                         [&] { addFinger(mesh, finger, tones); }});
    }
    parts.push_back({far, [&]
    {
        if (back) addBack(mesh, hand, tones);
        else      addInside(mesh, hand, tones);
    }});
    for (std::size_t i = 0; i < dice.size(); ++i)
    {
        constexpr float behind = 50.0f;
        const float own = farOff(dice[i]);
        // From an open palm they rise, and are over the fingers until they come down
        const bool  over = held ? facing <= 0.62f
                                : own < far - 0.4f || (!back && dice[i].z > middle.z);
        const float depth = !over ? own + behind : held ? own : own - behind;
        parts.push_back({depth, [&drawDie, i] { drawDie(i); }});
    }
    std::ranges::stable_sort(parts, std::greater{}, &Part::far);
    for (const Part& part : parts) part.draw();

    constexpr Tones white{{{120, 125, 140}, {195, 200, 214}, {242, 245, 251}, {255, 255, 255}}};
    addOutline(mesh, hand.cuff, white[0]);
    addBlob(mesh, hand.cuff, white, 0.3f, 1.0f);
    const Tones cloth{shaded(sleeve, 0.28f), shaded(sleeve, 0.55f), sleeve,
                      mix(sleeve, sf::Color::White, 0.2f)};
    addOutline(mesh, hand.arm, cloth[0]);
    addBlob(mesh, hand.arm, cloth, 0.3f, 0.9f);
}

//----------------------------------------------------------------
