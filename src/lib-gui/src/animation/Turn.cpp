//----------------------------------------------------------------
//
// File: Turn.cpp
//
//----------------------------------------------------------------

#include <gui/animation/Turn.h>
#include <cmath>

using namespace Gui;

//----------------------------------------------------------------

Turn
Turn::about(sf::Vector3f axis, float angle)
{
    const sf::Vector3f v = axis.normalized() * std::sin(angle / 2.0f);
    return {std::cos(angle / 2.0f), v.x, v.y, v.z};
}

//----------------------------------------------------------------

Turn
Gui::operator*(const Turn& a, const Turn& b)
{
    return {a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
            a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
            a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w};
}

//----------------------------------------------------------------

sf::Vector3f
Turn::operator()(sf::Vector3f point) const
{
    const Turn p = *this * Turn{0.0f, point.x, point.y, point.z} * Turn{w, -x, -y, -z};
    return {p.x, p.y, p.z};
}

//----------------------------------------------------------------
