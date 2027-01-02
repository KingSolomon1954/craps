//----------------------------------------------------------------
//
// File: DiceThrow.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/animation/Turn.h>
#include <SFML/System/Vector3.hpp>
#include <array>
#include <cstddef>
#include <vector>

namespace Gui {

/// The ways to throw
enum class ThrowStyle
{
    WallSmacker,    ///< Straight and hard at the wall
    FistShaker,     ///< Low, with a good bounce
    HandSpread,     ///< The dice part as they fly
    TwoFinger,      ///< A short toss with little spin
    Lob,            ///< High and slow
    Backhand        ///< Spinning sideways
};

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
    DiceThrow(ThrowStyle style, std::size_t seat, std::array<unsigned, 2> dice, unsigned seed);
    /// @}

    /// @name Observers
    /// @{
    std::array<DiePose, 2> at(float seconds) const;
    float length() const;                                ///< In seconds, until both lie still
    static ThrowStyle styleOf(std::size_t seat);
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

@li A throw starts at the side of the table where the shooter sits.
@li The style gives the height, the bounces, the wall and the spin. The seed changes all of
    it a little, so no two throws look the same. The same seed gives the same throw.
@li A turning die is lifted so that no corner goes into the felt.
@li For now the style belongs to the seat.

*/

} // namespace Gui

//----------------------------------------------------------------
