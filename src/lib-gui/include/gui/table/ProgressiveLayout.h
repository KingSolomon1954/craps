//----------------------------------------------------------------
//
// File: ProgressiveLayout.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/model/ShownTable.h>
#include <SFML/Graphics/Rect.hpp>
#include <cstddef>
#include <optional>
#include <vector>

namespace Gui {

/// The boxes of one progressive bet: the first takes the bet, and then there is
/// one for each count.
struct ProgressiveRow
{
    const ShownLadder* ladder = nullptr;  ///< In the table the layout is for
    sf::Vector2f       corner;
    float              boxWide = 0.0f;
    bool               inGrid  = false;   ///< One number of several, below each other
    bool               first   = false;   ///< The top one there, or on its own

    BetPlace      place() const { return {BetName::Invalid, ladder->number, ladder->kind}; }
    sf::FloatRect box(unsigned count) const;
    sf::Vector2f  marker(unsigned count, std::size_t seat) const;
};

class ProgressiveLayout
{
public:
    static constexpr sf::Vector2f size{1448.0f, 742.0f};
    static constexpr float boxHigh      = 38.0f;
    static constexpr float markerRadius = 7.5f;

    explicit ProgressiveLayout(const ShownTable& table);

    struct Box
    {
        const ProgressiveRow* row;
        unsigned              count;
    };
    struct Marker
    {
        std::size_t             seat;
        const ShownProgressive* bet;      ///< In the table the layout is for
        const ProgressiveRow*   row;
    };

    /// @name Observers
    /// @{
    const std::vector<ProgressiveRow>& rows() const { return rows_; }
    std::optional<Box>    boxAt(sf::Vector2f point) const;
    std::optional<Marker> markerAt(sf::Vector2f point) const;
    std::vector<Marker>   markers() const;
    /// @}

private:
    const ShownTable&           table_;
    std::vector<ProgressiveRow> rows_;
};

/*-----------------------------------------------------------*//**

@class ProgressiveLayout

@brief Where the boxes and markers of the progressive bets are.

@li The bets have the same places as in the console's window. The bets that take
    a number are in four grids at the bottom.
@li The number of boxes comes from the ladders of the table. Boxes get narrower
    when a table has a longer ladder than usual.
@li A seat always has the same place in a box, three across and two down, as on
    the felt.

Points are in design units from the corner of the window. It is made for one
copy of the table and must not outlive it. It draws nothing.

*/

} // namespace Gui

//----------------------------------------------------------------
