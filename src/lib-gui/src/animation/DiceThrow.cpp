//----------------------------------------------------------------
//
// File: DiceThrow.cpp
//
//----------------------------------------------------------------

#include <gui/animation/DiceThrow.h>
#include <algorithm>
#include <cmath>
#include <numbers>
#include <random>

using namespace Gui;

namespace {

constexpr float pi   = std::numbers::pi_v<float>;
constexpr float lies = 0.5f;     ///< The middle of a die on the felt

/// What a style is like
struct Manner
{
    float        release;     ///< Height of the hand
    float        arc;         ///< Above that
    bool         bounces;     ///< On the felt, before the wall
    float        hitsWall;    ///< How high
    float        whenWall;    ///< In seconds
    float        back;        ///< Height of the hop from the wall
    float        apart;       ///< The dice, from the middle of both, in flight
    sf::Vector3f axis;
    float        turns;
};

Manner
mannerOf(ThrowStyle style)
{
    switch (style)
    {
        case ThrowStyle::WallSmacker:
            return {2.2f, 0.5f, false, 1.7f, 0.46f, 0.7f, 0.80f, {-1.0f, 0.2f, 0.1f}, 3.4f};
        case ThrowStyle::FistShaker:
            return {2.4f, 0.5f, true,  1.0f, 0.68f, 0.6f, 0.75f, {-1.0f, 0.25f, 0.2f}, 2.7f};
        case ThrowStyle::HandSpread:
            return {1.8f, 0.9f, true,  0.9f, 0.74f, 0.5f, 1.35f, {-0.8f, 0.7f, 0.3f}, 2.5f};
        case ThrowStyle::TwoFinger:
            return {1.6f, 1.1f, true,  0.8f, 0.80f, 0.5f, 0.72f, {-1.0f, 0.0f, 0.0f}, 2.0f};
        case ThrowStyle::Lob:
            return {2.0f, 2.3f, true,  0.9f, 0.96f, 0.4f, 0.85f, {-0.7f, -0.6f, 0.4f}, 2.2f};
        case ThrowStyle::Backhand:
            return {1.4f, 0.4f, true,  0.9f, 0.70f, 0.5f, 0.90f, {-0.4f, 0.3f, 1.0f}, 2.8f};
    }
    return {};
}

//----------------------------------------------------------------

/// Where the hand lets go
sf::Vector3f
handOf(std::size_t seat, float high)
{
    switch (seat)
    {
        case 0:  return {-6.6f, -0.8f, high};
        case 5:  return { 6.6f, -0.8f, high};
        default: return {-3.9f + 2.6f * static_cast<float>(seat - 1), -5.0f, high};
    }
}

} // namespace

//----------------------------------------------------------------

ThrowStyle
DiceThrow::styleOf(std::size_t seat)
{
    constexpr std::array<ThrowStyle, 6> styles
    {
        ThrowStyle::WallSmacker, ThrowStyle::FistShaker, ThrowStyle::HandSpread,
        ThrowStyle::TwoFinger,   ThrowStyle::Lob,        ThrowStyle::Backhand
    };
    return styles[std::min(seat, styles.size() - 1)];
}

//----------------------------------------------------------------
//
// Opposite sides add up to seven.
//
sf::Vector3f
DiceThrow::normal(unsigned face)
{
    switch (face)
    {
        case 1:  return { 0.0f,  0.0f,  1.0f};
        case 2:  return { 0.0f, -1.0f,  0.0f};
        case 3:  return { 1.0f,  0.0f,  0.0f};
        case 4:  return {-1.0f,  0.0f,  0.0f};
        case 5:  return { 0.0f,  1.0f,  0.0f};
        default: return { 0.0f,  0.0f, -1.0f};
    }
}

//----------------------------------------------------------------

Turn
DiceThrow::faceUp(unsigned face)
{
    switch (face)
    {
        case 1:  return {};
        case 2:  return Turn::about({1.0f, 0.0f, 0.0f}, -pi / 2.0f);
        case 3:  return Turn::about({0.0f, 1.0f, 0.0f}, -pi / 2.0f);
        case 4:  return Turn::about({0.0f, 1.0f, 0.0f},  pi / 2.0f);
        case 5:  return Turn::about({1.0f, 0.0f, 0.0f},  pi / 2.0f);
        default: return Turn::about({1.0f, 0.0f, 0.0f},  pi);
    }
}

//----------------------------------------------------------------
//
// One of the dice stays to the left of the other all the way, so they do not meet.
//
DiceThrow::DiceThrow(ThrowStyle style, std::size_t seat, std::array<unsigned, 2> dice,
                     unsigned seed)
{
    std::minstd_rand random(seed * 7919u + 17u);
    const auto between = [&random](float low, float high)
    {
        return std::uniform_real_distribution<float>(low, high)(random);
    };

    const Manner       manner = mannerOf(style);
    const sf::Vector3f hand   = handOf(seat, manner.release);
    // It ends on the other side of the middle, seen from the shooter
    const float        endX   = std::clamp(-hand.x * 0.15f, -0.8f, 0.8f) + between(-0.9f, 0.9f);
    const float        endY   = between(-0.9f, 0.4f);
    const float        wallX  = std::clamp(hand.x * 0.3f + endX * 0.7f, -3.0f, 3.0f);

    for (std::size_t which = 0; which < dice_.size(); ++which)
    {
        const float side  = which == 0 ? -1.0f : 1.0f;
        const float later = which == 0 ? 0.0f : between(0.02f, 0.08f);
        const float reach = DiceThrow::wall - 0.75f;
        Die& die = dice_[which];

        const sf::Vector3f start = hand + sf::Vector3f{side * 0.72f, between(-0.3f, 0.3f), 0.0f};
        const sf::Vector3f hit{wallX + side * manner.apart * between(1.0f, 1.25f), reach,
                               manner.hitsWall * between(0.85f, 1.15f)};
        const sf::Vector3f end{endX + side * between(0.95f, 1.7f), endY + between(-0.5f, 0.5f),
                               lies};
        const float whenWall = manner.whenWall * between(0.95f, 1.05f) + later;
        if (manner.bounces)
        {
            const float part = 0.66f;
            sf::Vector3f bounce = start + (hit - start) * part;
            bounce.x = wallX * part + hand.x * (1.0f - part) + side * manner.apart;
            bounce.z = lies;
            die.stops.push_back({0.0f, start, manner.arc});
            die.stops.push_back({whenWall * part, bounce, 0.45f});
        }
        else die.stops.push_back({0.0f, start, manner.arc});
        die.stops.push_back({whenWall, hit, manner.back});

        // Back from the wall, in lower and lower hops
        float when = whenWall;
        const auto onward = [&](float seconds, float part, float hop)
        {
            when += seconds * between(0.95f, 1.05f);
            sf::Vector3f there = hit + (end - hit) * part;
            there.z = lies;
            die.stops.push_back({when, there, hop});
        };
        onward(0.34f, 0.62f, 0.28f);
        onward(0.25f, 0.90f, 0.07f);
        onward(0.20f, 1.00f, 0.0f);

        die.rest  = Turn::about({0.0f, 0.0f, 1.0f}, between(-0.7f, 0.7f)) * faceUp(dice[which]);
        die.axis  = manner.axis + sf::Vector3f{between(-0.2f, 0.2f), between(-0.25f, 0.25f),
                                               between(-0.2f, 0.2f)};
        die.turns = manner.turns * between(0.9f, 1.15f);
    }
}

//----------------------------------------------------------------

float
DiceThrow::length() const
{
    return std::max(dice_[0].stops.back().when, dice_[1].stops.back().when);
}

//----------------------------------------------------------------

std::array<DiePose, 2>
DiceThrow::at(float seconds) const
{
    return {poseOf(dice_[0], seconds), poseOf(dice_[1], seconds)};
}

//----------------------------------------------------------------

DiePose
DiceThrow::poseOf(const Die& die, float seconds)
{
    const auto&  stops = die.stops;
    const float  last  = stops.back().when;
    sf::Vector3f middle = stops.back().where;
    seconds = std::max(0.0f, seconds);
    for (std::size_t i = 0; i + 1 < stops.size(); ++i)
    {
        const Stop& from = stops[i];
        const Stop& to   = stops[i + 1];
        if (seconds >= to.when) continue;
        const float part = (seconds - from.when) / (to.when - from.when);
        middle    = from.where + (to.where - from.where) * part;
        middle.z += 4.0f * from.hop * part * (1.0f - part);
        break;
    }

    const float left = std::max(0.0f, 1.0f - seconds / last);
    const Turn  turn = Turn::about(die.axis, die.turns * 2.0f * pi * std::pow(left, 1.35f)) *
                       die.rest;
    float lowest = 0.0f;
    for (unsigned corner = 0; corner < 8; ++corner)
    {
        constexpr float out = 0.42f;      // The corners are round
        const sf::Vector3f at = turn({corner & 1 ? out : -out, corner & 2 ? out : -out,
                                      corner & 4 ? out : -out});
        lowest = std::min(lowest, at.z);
    }
    middle.z = std::max(middle.z, 0.08f - lowest);
    return {middle, turn};
}

//----------------------------------------------------------------
