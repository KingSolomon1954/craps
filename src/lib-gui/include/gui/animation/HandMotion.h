//----------------------------------------------------------------
//
// File: HandMotion.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/animation/PlayerHands.h>
#include <gui/animation/Turn.h>
#include <SFML/System/Vector3.hpp>
#include <array>
#include <cstddef>
#include <vector>

namespace Gui {

/// A round part of the hand. Two make a bone with its flesh.
struct Ball
{
    sf::Vector3f middle;
    float        radius = 0.0f;
};

/// Where all of a hand is
struct HandShape
{
    struct Finger
    {
        std::array<Ball, 4> joints;       ///< From the knuckle to the tip
        sf::Vector3f        nail;         ///< The way it faces
        bool                straight = false;
    };
    std::array<Ball, 8>   palm;
    std::array<Finger, 5> fingers;        ///< From the index finger, and the thumb last
    std::array<Ball, 2>   wrist;
    std::array<Ball, 2>   cuff;
    std::array<Ball, 2>   arm;
    sf::Vector3f          origin;         ///< Of the hand's own measures: the wrist,
    Turn                  turn;           ///< y to the fingers and z out of its back

    static constexpr float scale = 0.8f;  ///< 1 of its own measures, in die edges
    sf::Vector3f at(sf::Vector3f own) const { return origin + turn(own * scale); }
};

class HandMotion
{
public:
    /// @name Lifecycle
    /// @{
    HandMotion(ThrowStyle style, std::size_t seat);
    /// @}

    /// @name Observers
    /// @{
    HandShape at(float seconds) const;
    std::array<sf::Vector3f, 2> diceAt(float seconds) const;   ///< While it holds them, left first
    float release() const { return release_; }                 ///< In seconds
    float length() const  { return keys_.back().when; }        ///< It is out of sight then
    /// @}

private:
    static constexpr std::size_t numParts = 28;
    using Pose = std::array<float, numParts>;
    struct Key
    {
        float when;
        Pose  pose;
    };
    std::vector<Key>            keys_;
    float                       release_ = 0.0f;
    std::array<sf::Vector3f, 2> dice_;      ///< In the hand's own measures
    sf::Vector3f                place_;     ///< Where the hand of that seat comes in
    Turn                        facing_;

    Pose poseAt(float seconds) const;
    sf::Vector3f toTable(sf::Vector3f point) const { return place_ + facing_(point); }

    friend struct HandKeys;
};

/*-----------------------------------------------------------*//**

@class HandMotion

@brief How a hand gets the dice ready, throws them and goes away, for any moment.

A hand is a few bones with their lengths. A pose is the place of the wrist, the turn of the
hand and the bend of each joint. A style is a handful of poses with their times. In between
the joints move smoothly, and without a stop where they only pass through.

@li The measures are those of DiceThrow: a die is 1 wide, and z is up from the felt.
@li All are right hands. The seat says from where it comes: from below at the four seats
    of the long side, and from the left or the right at the ends of the table.
@li It knows nothing about the speed setting. DiceShow makes the time longer or shorter.

*/

} // namespace Gui

//----------------------------------------------------------------
