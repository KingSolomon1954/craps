//----------------------------------------------------------------
//
// File: RollMenu.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/menus/Menu.h>
#include <gui/model/ShownTable.h>
#include <gui/model/TableAction.h>
#include <gui/style/TableStyle.h>
#include <optional>
#include <vector>

namespace Gui {

class RollMenu
{
public:
    /// The windows it opens
    enum class Window { DeepRolls };

    /// What choosing an item came to
    struct Choice
    {
        TableAction action{};
        std::optional<Window> window{};   ///< Open that one, or close it
        std::optional<StatsPage> statistics{};   ///< Of the table
    };

    /// @name Modifiers
    /// @{
    void open(sf::Vector2f corner) { corner_ = corner; formats_ = false; }
    void close() { corner_.reset(); }
    Choice press(const ShownTable& table, sf::Vector2f point);
    Choice key(const ShownTable& table, char key);
    /// @}

    /// @name Observers
    /// @{
    bool isOpen() const { return corner_.has_value(); }
    Menu menu(const ShownTable& table, const std::vector<Window>& open = {}) const;
    void draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
              const std::vector<Window>& open, std::optional<sf::Vector2f> mouse) const;
    /// @}

private:
    std::optional<sf::Vector2f> corner_;   ///< Nothing when closed
    bool formats_ = false;                 ///< On the page of the formats

    Choice choose(const MenuItem& item);
};

/*-----------------------------------------------------------*//**

@class RollMenu

@brief The menu of the roll history, opened with the right button.

@li The formats are on a second page, each shown as what it makes of the same
    rolls. A dot marks the one in effect, and the windows that are open.
@li Escape goes back from the formats, and closes the menu. So does a click
    outside of it.
@li Opening windows is left to the caller.

*/

} // namespace Gui

//----------------------------------------------------------------
