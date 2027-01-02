//----------------------------------------------------------------
//
// File: Turn.h
//
//----------------------------------------------------------------

#pragma once

#include <SFML/System/Vector3.hpp>

namespace Gui {

/// How something is turned in space (a quaternion). a * b is first b, then a.
struct Turn
{
    float w = 1.0f;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    static Turn about(sf::Vector3f axis, float angle);   ///< In radians
    Turn back() const { return {w, -x, -y, -z}; }        ///< Undoes it
    sf::Vector3f operator()(sf::Vector3f point) const;
};

Turn operator*(const Turn& a, const Turn& b);

} // namespace Gui

//----------------------------------------------------------------
