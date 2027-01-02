//----------------------------------------------------------------
//
// File: HandMotion.cpp
//
//----------------------------------------------------------------

#include <gui/animation/HandMotion.h>
#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

using namespace Gui;

namespace {

constexpr float degree = std::numbers::pi_v<float> / 180.0f;

/// Where things are in a pose
constexpr std::size_t wristPart  = 0;
constexpr std::size_t turnPart   = 3;
constexpr std::size_t curlPart   = 6;
constexpr std::size_t spreadPart = 18;
constexpr std::size_t thumbPart  = 22;
constexpr std::size_t elbowPart  = 25;

/// The bones of a finger, in the hand's own measures
struct Bones
{
    sf::Vector3f         knuckle;
    std::array<float, 3> lengths;
    std::array<float, 4> radii;
};
constexpr std::array<Bones, 4> fingerBones
{{
    {{-0.98f, 2.35f,  0.00f}, {1.20f, 0.78f, 0.58f}, {0.36f, 0.33f, 0.30f, 0.27f}},
    {{-0.32f, 2.55f,  0.05f}, {1.35f, 0.88f, 0.62f}, {0.37f, 0.34f, 0.31f, 0.28f}},
    {{ 0.34f, 2.45f,  0.03f}, {1.25f, 0.82f, 0.60f}, {0.36f, 0.33f, 0.30f, 0.27f}},
    {{ 0.95f, 2.15f, -0.03f}, {0.95f, 0.58f, 0.52f}, {0.32f, 0.29f, 0.26f, 0.24f}}
}};
constexpr Bones thumbBones{{-0.72f, 0.50f, -0.20f}, {1.15f, 0.90f, 0.68f},
                           {0.50f, 0.42f, 0.37f, 0.31f}};
constexpr std::array<Ball, 8> palmBalls
{{
    {{-0.50f, 0.15f,  0.00f}, 0.52f}, {{ 0.50f, 0.15f,  0.00f}, 0.50f},
    {{-0.95f, 2.20f,  0.00f}, 0.42f}, {{-0.30f, 2.45f,  0.03f}, 0.44f},
    {{ 0.34f, 2.35f,  0.02f}, 0.43f}, {{ 0.90f, 2.05f, -0.03f}, 0.40f},
    {{ 0.85f, 1.00f, -0.05f}, 0.50f}, {{-0.80f, 1.10f, -0.05f}, 0.50f}
}};

//----------------------------------------------------------------

Turn
aboutZ(float degrees)
{
    return Turn::about({0.0f, 0.0f, 1.0f}, degrees * degree);
}

using Curl = std::array<float, 3>;        ///< Of each joint of a finger, in degrees

/// 0 is straight and 1 a fist
constexpr Curl
curl(float part)
{
    return {70.0f * part, 95.0f * part, 55.0f * part};
}

using Curls = std::array<Curl, 4>;

constexpr Curls
all(float part)
{
    return {curl(part), curl(part), curl(part), curl(part)};
}

using Spread = std::array<float, 4>;      ///< Of each finger to the thumb's side, in degrees
constexpr Spread together{3.0f, 1.0f, -1.0f, -4.0f};
constexpr Spread fan{30.0f, 9.0f, -12.0f, -34.0f};

} // namespace

//----------------------------------------------------------------

namespace Gui {

/// Writes down the poses of a style
struct HandKeys
{
    HandMotion& motion;

    struct Bend
    {
        sf::Vector3f wrist;                 ///< From where the hand comes in
        sf::Vector3f turn;                  ///< Yaw, pitch and roll, in degrees
        Curls        curls  = all(0.3f);
        Spread       spread = {8.0f, 2.0f, -4.0f, -11.0f};
        sf::Vector3f thumb  = {42.0f, 18.0f, 12.0f};  ///< Out, down and bent, in degrees
        float        elbow  = 0.0f;         ///< To the right of the wrist
    };

    void add(float when, const Bend& bend)
    {
        HandMotion::Pose pose{};
        const auto put = [&pose](std::size_t part, sf::Vector3f v)
        {
            pose[part]     = v.x;
            pose[part + 1] = v.y;
            pose[part + 2] = v.z;
        };
        put(wristPart, bend.wrist);
        put(turnPart, bend.turn);
        for (std::size_t finger = 0; finger < 4; ++finger)
        {
            const Curl& c = bend.curls[finger];
            put(curlPart + 3 * finger, {c[0], c[1], c[2]});
            pose[spreadPart + finger] = bend.spread[finger];
        }
        put(thumbPart, bend.thumb);
        put(elbowPart, {bend.wrist.x * 0.85f + 0.3f + bend.elbow, -7.5f + bend.elbow * 0.35f,
                        bend.wrist.z * 0.5f + 1.2f});
        motion.keys_.push_back({when, pose});
    }

    void letGoAt(float when, sf::Vector3f one, sf::Vector3f other)
    {
        motion.release_ = when;
        motion.dice_    = {one, other};
    }

    void wallSmacker();
    void fistShaker();
    void handSpread();
    void twoFinger();
    void lob();
    void backhand();
};

} // namespace Gui

//----------------------------------------------------------------

void
HandKeys::wallSmacker()
{
    const sf::Vector3f thumb{18.0f, 42.0f, 18.0f};
    letGoAt(0.62f, {-0.50f, 2.85f, -0.86f}, {0.70f, 2.75f, -0.86f});
    add(0.00f, {{-0.1f, -1.2f, 1.9f}, {0.0f,  12.0f, 0.0f}, all(0.42f), together, thumb});
    add(0.38f, {{ 0.2f, -1.4f, 2.6f}, {0.0f,  34.0f, 0.0f}, all(0.42f), together, thumb});
    add(0.62f, {{ 0.0f,  0.7f, 1.9f}, {0.0f,   2.0f, 0.0f}, all(0.15f),
                {6.0f, 2.0f, -2.0f, -8.0f}, {35.0f, 25.0f, 8.0f}});
    add(0.82f, {{ 0.0f,  1.7f, 1.8f}, {0.0f, -12.0f, 0.0f}, all(0.02f),
                {7.0f, 2.0f, -3.0f, -9.0f}, {40.0f, 15.0f, 5.0f}});
    add(1.35f, {{-0.3f, -6.5f, 2.0f}, {}});
}

//----------------------------------------------------------------

void
HandKeys::fistShaker()
{
    const Curls        fist = all(0.86f);
    const sf::Vector3f thumb{8.0f, 40.0f, 40.0f};
    letGoAt(1.33f, {-0.48f, 2.2f, -0.95f}, {0.60f, 2.1f, -0.95f});
    add(0.0f, {{-0.6f, -1.2f, 1.9f}, {-12.0f, 12.0f, 62.0f}, fist, together, thumb});
    for (int i = 1; i <= 6; ++i)
    {
        const float side = i % 2 == 1 ? 1.0f : -1.0f;
        add(0.15f * static_cast<float>(i),
            {{-0.4f + 0.42f * side, -0.7f, 2.1f + (side > 0.0f ? 0.25f : 0.0f)},
             {-10.0f + 13.0f * side, 14.0f + 8.0f * side, 62.0f}, fist, together, thumb});
    }
    add(1.12f, {{-0.7f, -1.7f, 2.3f}, { -8.0f,  28.0f, 45.0f}, fist, together, thumb});
    add(1.33f, {{ 0.1f,  0.3f, 1.7f}, {-10.0f,   0.0f, 18.0f}, all(0.22f),
                {10.0f, 3.0f, -4.0f, -12.0f}, {50.0f, 15.0f, 5.0f}});
    add(1.52f, {{ 0.4f,  0.9f, 1.7f}, {-12.0f,  -8.0f,  5.0f}, all(0.06f),
                {14.0f, 4.0f, -5.0f, -16.0f}, {56.0f, 12.0f, 2.0f}});
    add(2.05f, {{-0.8f, -6.5f, 2.0f}, {-5.0f, 0.0f, 0.0f}});
}

//----------------------------------------------------------------

void
HandKeys::handSpread()
{
    const sf::Vector3f thumb{12.0f, 45.0f, 25.0f};
    letGoAt(0.62f, {-0.58f, 2.5f, -0.95f}, {0.68f, 2.5f, -0.95f});
    add(0.00f, {{ 0.1f, -1.2f, 2.1f}, {0.0f,  6.0f, 0.0f}, all(0.62f), together, thumb});
    add(0.34f, {{ 0.2f, -1.6f, 2.2f}, {0.0f, 22.0f, 0.0f}, all(0.66f), together, thumb});
    add(0.62f, {{-0.1f,  0.3f, 1.8f}, {0.0f,  2.0f, 0.0f}, all(0.20f),
                {16.0f, 5.0f, -6.0f, -18.0f}, {50.0f, 20.0f, 5.0f}});
    add(0.80f, {{-0.1f,  0.8f, 1.7f}, {0.0f,  6.0f, 0.0f}, all(0.0f), fan, {78.0f, 2.0f, -4.0f}});
    add(1.02f, {{-0.1f,  0.8f, 1.7f}, {0.0f,  8.0f, 0.0f}, all(0.0f), fan, {80.0f, 0.0f, -4.0f}});
    add(1.50f, {{-0.1f, -6.5f, 2.0f}, {}});
}

//----------------------------------------------------------------

void
HandKeys::twoFinger()
{
    const auto two = [](Curl index, Curl middle, float others)
    {
        return Curls{index, middle, curl(others), curl(others)};
    };
    const Spread       spread{3.0f, -3.0f, -3.0f, -6.0f};
    const sf::Vector3f thumb{-4.0f, 52.0f, 10.0f};
    letGoAt(0.66f, {-1.14f, 3.95f, -0.98f}, {0.06f, 4.15f, -0.95f});
    add(0.00f, {{ 0.0f, -0.4f, 2.35f}, {8.0f,   2.0f, 12.0f},
                two({22.0f, 28.0f, 14.0f}, {22.0f, 30.0f, 14.0f}, 1.0f), spread, thumb});
    add(0.40f, {{ 0.0f, -0.3f, 2.6f}, {8.0f, -14.0f, 12.0f},
                two({30.0f, 34.0f, 16.0f}, {30.0f, 36.0f, 16.0f}, 1.0f), spread, thumb});
    add(0.66f, {{-0.1f, -0.1f, 2.2f}, {6.0f,   8.0f,  8.0f},
                two({10.0f, 10.0f, 6.0f}, {10.0f, 12.0f, 6.0f}, 0.95f),
                {5.0f, -3.0f, -3.0f, -6.0f}, {22.0f, 36.0f, 6.0f}});
    add(0.86f, {{-0.1f,  0.1f, 2.1f}, {6.0f,  20.0f,  5.0f},
                two({0.0f, 4.0f, 2.0f}, {0.0f, 4.0f, 2.0f}, 0.9f),
                {8.0f, -4.0f, -3.0f, -6.0f}, {34.0f, 24.0f, 4.0f}});
    add(1.42f, {{ 0.1f, -6.5f, 2.0f}, {}});
}

//----------------------------------------------------------------

void
HandKeys::lob()
{
    const Spread cup{6.0f, 2.0f, -3.0f, -9.0f};
    letGoAt(0.60f, {0.72f, 1.95f, -1.0f}, {-0.60f, 1.85f, -1.0f});   // Its back is down
    add(0.00f, {{0.0f, -0.2f, 1.4f}, {6.0f,   4.0f, 180.0f}, all(0.34f), cup,
                {44.0f, 14.0f, 16.0f}});
    add(0.34f, {{0.1f, -0.5f, 0.9f}, {6.0f, -10.0f, 180.0f}, all(0.38f), cup,
                {42.0f, 16.0f, 18.0f}});
    add(0.60f, {{0.0f, -0.1f, 1.9f}, {6.0f,   6.0f, 180.0f}, all(0.20f),
                {8.0f, 2.0f, -3.0f, -10.0f}, {46.0f, 10.0f, 10.0f}});
    // It stops, and the dice go on
    add(0.74f, {{0.0f,  0.0f, 2.2f}, {6.0f,  10.0f, 180.0f}, all(0.10f),
                {11.0f, 3.0f, -5.0f, -14.0f}, {50.0f, 6.0f, 6.0f}});
    add(0.94f, {{0.0f, -1.5f, 1.8f}, {6.0f,   2.0f, 180.0f}, all(0.16f),
                {10.0f, 3.0f, -4.0f, -12.0f}, {48.0f, 8.0f, 8.0f}});
    add(1.35f, {{0.1f, -6.5f, 1.8f}, {0.0f,   0.0f, 180.0f}});
}

//----------------------------------------------------------------

void
HandKeys::backhand()
{
    const sf::Vector3f thumb{14.0f, 36.0f, 22.0f};
    letGoAt(0.64f, {-0.45f, 2.3f, -0.95f}, {0.68f, 2.3f, -0.95f});
    add(0.00f, {{ 0.0f, 0.9f, 1.8f}, { 42.0f, 4.0f, 68.0f}, all(0.55f), together, thumb, 4.0f});
    add(0.38f, {{-0.7f, 1.1f, 1.9f}, { 66.0f, 4.0f, 72.0f}, all(0.62f), together, thumb, 4.0f});
    add(0.64f, {{ 0.2f, 1.1f, 1.9f}, { 22.0f, 2.0f, 66.0f}, all(0.20f),
                {7.0f, 2.0f, -3.0f, -9.0f}, {34.0f, 20.0f, 8.0f}, 4.0f});
    add(0.86f, {{ 1.0f, 1.1f, 1.9f}, {-24.0f, 4.0f, 55.0f}, all(0.04f),
                {10.0f, 3.0f, -4.0f, -13.0f}, {44.0f, 12.0f, 4.0f}, 4.0f});
    add(1.45f, {{ 4.3f, -6.5f, 2.0f}, {-10.0f, 0.0f, 40.0f}, all(0.3f), together, thumb, 4.0f});
}

//----------------------------------------------------------------

HandMotion::HandMotion(ThrowStyle style, std::size_t seat)
{
    switch (seat)
    {
        case 0:
            place_  = {-3.5f, -2.1f, 0.0f};
            facing_ = aboutZ(-52.0f);
            break;
        case 5:
            place_  = {3.5f, -2.1f, 0.0f};
            facing_ = aboutZ(52.0f);
            break;
        default:
            place_  = {-2.0f + 1.35f * static_cast<float>(seat - 1), -4.0f, 0.0f};
            // It swings far to the left first, and would be out of sight
            if (style == ThrowStyle::Backhand) place_.x = std::max(place_.x, -0.9f);
            break;
    }
    HandKeys keys{*this};
    switch (style)
    {
        case ThrowStyle::WallSmacker: keys.wallSmacker(); break;
        case ThrowStyle::FistShaker:  keys.fistShaker();  break;
        case ThrowStyle::HandSpread:  keys.handSpread();  break;
        case ThrowStyle::TwoFinger:   keys.twoFinger();   break;
        case ThrowStyle::Lob:         keys.lob();         break;
        case ThrowStyle::Backhand:    keys.backhand();    break;
    }
    const auto dice = diceAt(release_);
    if (dice[0].x > dice[1].x) std::swap(dice_[0], dice_[1]);
}

//----------------------------------------------------------------
//
// Cubic pieces. Where a part of the pose turns back it stops. Where it only passes a pose it
// goes on, with a speed between those before and after, which never takes it too far.
//
HandMotion::Pose
HandMotion::poseAt(float seconds) const
{
    if (seconds <= keys_.front().when) return keys_.front().pose;
    if (seconds >= keys_.back().when)  return keys_.back().pose;
    std::size_t i = 0;
    while (seconds >= keys_[i + 1].when) ++i;

    const auto speed = [this](std::size_t key, std::size_t part)     // At that pose
    {
        if (key == 0 || key + 1 == keys_.size()) return 0.0f;
        const auto slope = [&](std::size_t from)
        {
            return (keys_[from + 1].pose[part] - keys_[from].pose[part]) /
                   (keys_[from + 1].when - keys_[from].when);
        };
        const float before = slope(key - 1);
        const float after  = slope(key);
        return before * after <= 0.0f ? 0.0f : 2.0f * before * after / (before + after);
    };
    const float span = keys_[i + 1].when - keys_[i].when;
    const float t    = (seconds - keys_[i].when) / span;
    Pose pose{};
    for (std::size_t part = 0; part < numParts; ++part)
    {
        const float from = keys_[i].pose[part];
        const float to   = keys_[i + 1].pose[part];
        pose[part] = from + (to - from) * t * t * (3.0f - 2.0f * t) +
                     span * t * (1.0f - t) * ((1.0f - t) * speed(i, part) - t * speed(i + 1, part));
    }
    return pose;
}

//----------------------------------------------------------------

HandShape
HandMotion::at(float seconds) const
{
    const Pose pose = poseAt(seconds);
    const auto get  = [&pose](std::size_t part)
    {
        return sf::Vector3f{pose[part], pose[part + 1], pose[part + 2]};
    };
    const sf::Vector3f turn = get(turnPart);
    HandShape hand;
    hand.origin = toTable(get(wristPart));
    hand.turn   = facing_ * aboutZ(turn.x) * Turn::about({1.0f, 0.0f, 0.0f}, turn.y * degree) *
                  Turn::about({0.0f, 1.0f, 0.0f}, turn.z * degree);
    constexpr float scale = HandShape::scale;
    const auto ball = [&hand](sf::Vector3f own, float radius)
    {
        return Ball{hand.at(own), radius * scale};
    };
    for (std::size_t i = 0; i < palmBalls.size(); ++i)
    {
        hand.palm[i] = ball(palmBalls[i].middle, palmBalls[i].radius);
    }

    for (std::size_t which = 0; which < fingerBones.size(); ++which)
    {
        const Bones&       bones  = fingerBones[which];
        HandShape::Finger& finger = hand.fingers[which];
        const Turn         aside  = aboutZ(pose[spreadPart + which]);
        const sf::Vector3f bends  = get(curlPart + 3 * which);
        sf::Vector3f       own    = bones.knuckle;
        float              bend   = 0.0f;
        finger.joints[0] = ball(own, bones.radii[0]);
        for (std::size_t i = 0; i < 3; ++i)
        {
            bend += (i == 0 ? bends.x : i == 1 ? bends.y : bends.z) * degree;
            own  += aside({0.0f, std::cos(bend), -std::sin(bend)}) * bones.lengths[i];
            finger.joints[i + 1] = ball(own, bones.radii[i + 1]);
        }
        finger.nail     = hand.turn(aside({0.0f, std::sin(bend), std::cos(bend)}));
        finger.straight = bends.x < 50.0f && bends.x + bends.y + bends.z < 110.0f;
    }

    const sf::Vector3f thumb = get(thumbPart);
    HandShape::Finger& last  = hand.fingers.back();
    sf::Vector3f       own   = thumbBones.knuckle;
    last.joints[0] = ball(own, thumbBones.radii[0]);
    for (std::size_t i = 0; i < 3; ++i)
    {
        const float step = static_cast<float>(i);
        const float out  = (thumb.x - thumb.z * step) * degree;
        const float down = (thumb.y + thumb.z * 0.55f * step) * degree;
        own += sf::Vector3f{-std::sin(out) * std::cos(down), std::cos(out) * std::cos(down),
                            -std::sin(down)} * thumbBones.lengths[i];
        last.joints[i + 1] = ball(own, thumbBones.radii[i + 1]);
    }
    last.nail = hand.turn(sf::Vector3f{-0.45f, 0.0f, 0.9f}.normalized());

    const sf::Vector3f start = hand.at({0.0f, -0.15f, 0.0f});
    const sf::Vector3f along = (toTable(get(elbowPart)) - start).normalized();
    const auto sleeve = [&](float far, float radius)
    {
        return Ball{start + along * (far * scale), radius * scale};
    };
    hand.wrist = {ball({0.0f, 0.3f, 0.0f}, 0.55f), sleeve(0.6f, 0.58f)};
    hand.cuff  = {sleeve(0.55f, 0.74f), sleeve(1.0f, 0.80f)};
    hand.arm   = {sleeve(1.0f, 0.94f), sleeve(6.0f, 1.2f)};
    return hand;
}

//----------------------------------------------------------------

std::array<sf::Vector3f, 2>
HandMotion::diceAt(float seconds) const
{
    constexpr float least = 0.85f;     // No corner goes into the felt
    const HandShape hand  = at(std::min(seconds, release_));
    std::array<sf::Vector3f, 2> dice{hand.at(dice_[0]), hand.at(dice_[1])};
    for (sf::Vector3f& die : dice) die.z = std::max(die.z, least);
    return dice;
}

//----------------------------------------------------------------
