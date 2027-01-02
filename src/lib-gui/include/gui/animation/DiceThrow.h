//----------------------------------------------------------------
//
// File: DiceThrow.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/animation/PlayerHands.h>
#include <gui/animation/Turn.h>
#include <SFML/System/Vector3.hpp>
#include <array>
#include <vector>

namespace Gui {

/// Where a die is. Its edges are 1 long, x is to the right, y away to the wall, and z up
/// from the felt.
struct DiePose
{
    sf::Vector3f middle;
    Turn         turn;
};

class DiceThrow
{
public:
    static constexpr float wall = 3.9f;      ///< Its y

    /// @name Lifecycle
    /// @{
    /// The hand lets go of the dice at start, the one more to the left first
    DiceThrow(ThrowStyle style, const std::array<sf::Vector3f, 2>& start,
              std::array<unsigned, 2> dice, unsigned seed);
    /// @}

    /// @name Observers
    /// @{
    std::array<DiePose, 2> at(float seconds) const;
    float length() const;                                ///< In seconds, until both lie still
    static sf::Vector3f normal(unsigned face);           ///< Of a die that is not turned
    static Turn         faceUp(unsigned face);           ///< Brings it to the top
    /// @}

private:
    /// A place on the way. hop is how much higher than a straight line the way from here goes.
    struct Stop
    {
        float        when;
        sf::Vector3f where;
        float        hop;
    };
    struct Die
    {
        std::vector<Stop> stops;
        Turn              rest;      ///< In the end
        sf::Vector3f      axis;      ///< It spins about this
        float             turns;
    };
    std::array<Die, 2> dice_;

    static DiePose poseOf(const Die& die, float seconds);
};

/*-----------------------------------------------------------*//**

@class DiceThrow

@brief The way of two dice from the shooter to where they lie, for any moment.

The engine has already picked the dice, so the way is made from its end: each die lies with
its number up, and before that it is turned back by the spin it still has to go. There is no
physics.

@li A throw starts where the hand lets go, see HandMotion.
@li The style gives the height, the bounces, the wall and the spin. The seed changes all of
    it a little, so no two throws look the same. The same seed gives the same throw.
@li A turning die is lifted so that no corner goes into the felt.

*/

} // namespace Gui

//----------------------------------------------------------------
