//----------------------------------------------------------------
//
// File: TableLayout.h
//
//----------------------------------------------------------------

#pragma once

#include <craps/EnumBetName.h>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>
#include <array>
#include <cstddef>
#include <vector>

namespace Gui {

/// One location on the felt that holds bets.
struct TableSpot
{
    BetName        bet;         ///< The bet that is made or rests here
    unsigned       number;      ///< 4 to 10, or 0 for a bet without a number
    sf::FloatRect  area;        ///< The cell of the grid
    sf::Vector2f   chips;       ///< Middle of the six places for chips
    float          chipStep;    ///< From one place to the next, across

    /// A Come or Don't Come bet that moved here. It takes odds, no new bets.
    bool isResting() const;
};

/*-----------------------------------------------------------*//**

@struct TableSpot

@brief One location on the felt, in design units.

*/

class TableLayout
{
public:
    /// @name Sizes, in design units
    /// @{
    static constexpr sf::Vector2f screen{1920.0f, 1080.0f};
    static constexpr sf::FloatRect felt{{128.0f, 190.0f}, {1664.0f, 656.0f}};
    static constexpr float tagWidth      = 96.0f;   ///< LAY, PLACE and so on
    static constexpr float numberWidth   = 158.0f;  ///< Column of one number
    static constexpr float propsLeft     = 1172.0f; ///< Hardways and the rest
    static constexpr sf::FloatRect progressiveTitle{{propsLeft, 702.0f},
                                                    {620.0f, 46.0f}};
    static constexpr float chipDiameter  = 28.0f;
    static constexpr float oddsShift     = 7.0f;    ///< See oddsCenter()
    static constexpr std::size_t numSeats = 6;
    static constexpr std::array<unsigned, 6> numbers{4, 5, 6, 8, 9, 10};
    /// @}

    /// @name Lifecycle
    /// @{
    TableLayout();
    /// @}

    /// @name Observers
    /// @{
    const std::vector<TableSpot>& spots() const { return spots_; }
    const TableSpot* spotAt(sf::Vector2f point) const;
    const TableSpot* find(BetName bet, unsigned number = 0) const;
    /// The area with this corner, moved as needed to stay on the screen
    static sf::FloatRect onScreen(sf::Vector2f corner, sf::Vector2f size);
    static sf::Vector2f chipCenter(const TableSpot& spot, std::size_t seat);
    static sf::Vector2f betCenter (const TableSpot& spot, std::size_t seat);
    static sf::Vector2f oddsCenter(const TableSpot& spot, std::size_t seat);
    /// @}

private:
    std::vector<TableSpot> spots_;

    void addNumbers();
    void addLines();
    void addProps();
};

/*-----------------------------------------------------------*//**

@class TableLayout

@brief Where everything that takes a bet is on the felt.

Only places and sizes, no drawing, so it is tested without a window.
Everything is in design units of 1920 x 1080. See "The Table" in the
GUI part of the design document.

@li spotAt() gives the location under a point, or nullptr. Neighbors
    share a line, and a point on it belongs to the one to the right
    or below.
@li find() gives the location of a bet, or nullptr. A Come or Don't Come
    bet with a number is one that has moved to that number.
@li chipCenter() is where a seat's chip goes. A seat, 0 to 5, has the same
    place in every location: three across and two down.
@li A bet with odds uses betCenter() and oddsCenter() instead, which put the
    odds half behind the bet.

The progressive bets have a window of their own. Only the title of their strip
is here.

*/

} // namespace Gui

//----------------------------------------------------------------
