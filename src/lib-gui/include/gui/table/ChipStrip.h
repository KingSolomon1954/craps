//----------------------------------------------------------------
//
// File: ChipStrip.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/style/TableStyle.h>
#include <gen/MoneyUtils.h>
#include <SFML/Graphics/Rect.hpp>
#include <cstddef>
#include <optional>

namespace Gui {

class ChipStrip
{
public:
    static constexpr Gen::Money most = 1'000'000;  ///< The amount stops there

    /// @name Modifiers
    /// @{
    bool press(sf::Vector2f point, const TableStyle& style);
    void clear() { amount_ = 0; }
    /// @}

    /// @name Observers
    /// @{
    Gen::Money amount() const { return amount_; }
    void draw(Canvas& canvas, const TableStyle& style,
              std::optional<sf::Vector2f> mouse) const;
    static sf::Vector2f chipCenter(std::size_t chip);
    static sf::FloatRect clearButton();
    /// @}

private:
    Gen::Money amount_ = 0;
};

/*-----------------------------------------------------------*//**

@class ChipStrip

@brief The chips the user bets with, the amount they make, and Clear.

@li press() takes a click and says whether it was for the strip.
@li With no amount a click on the felt bets the last fill, and the strip
    says so in place of the amount.

*/

} // namespace Gui

//----------------------------------------------------------------
