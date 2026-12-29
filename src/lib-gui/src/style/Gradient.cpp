//----------------------------------------------------------------
//
// File: Gradient.cpp
//
//----------------------------------------------------------------

#include <gui/style/Gradient.h>
#include <algorithm>
#include <cmath>
#include <cstdint>

using namespace Gui;

//----------------------------------------------------------------

sf::Color
Gui::mix(sf::Color from, sf::Color to, float part)
{
    part = std::clamp(part, 0.0f, 1.0f);
    auto one = [part](std::uint8_t a, std::uint8_t b)
    {
        const float low = static_cast<float>(a);
        return static_cast<std::uint8_t>(
            std::lround(low + (static_cast<float>(b) - low) * part));
    };
    return {one(from.r, to.r), one(from.g, to.g),
            one(from.b, to.b), one(from.a, to.a)};
}

//----------------------------------------------------------------

Gradient::Gradient(sf::Color color)
    : Gradient(color, color, color)
{
}

//----------------------------------------------------------------

Gradient::Gradient(sf::Color t, sf::Color b)
    : Gradient(t, mix(t, b, 0.5f), b)
{
}

//----------------------------------------------------------------

Gradient::Gradient(sf::Color t, sf::Color m, sf::Color b)
    : top(t), middle(m), bottom(b)
{
}

//----------------------------------------------------------------

sf::Color
Gradient::at(float part) const
{
    return part < 0.5f ? mix(top, middle, part * 2.0f)
                       : mix(middle, bottom, part * 2.0f - 1.0f);
}

//----------------------------------------------------------------

sf::Color
Glow::at(sf::Vector2f point) const
{
    const float distance = (point - center).length() / radius;
    return mix(inner, outer, (distance - start) / (1.0f - start));
}

//----------------------------------------------------------------
