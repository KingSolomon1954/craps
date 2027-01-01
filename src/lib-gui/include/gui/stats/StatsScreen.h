//----------------------------------------------------------------
//
// File: StatsScreen.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/menus/Menu.h>
#include <gui/model/ShownStats.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace Gui {

class StatsScreen
{
public:
    enum class Page { Money, Bets, Numbers };

    /// One of the names at the left
    struct Entry
    {
        StatsSubject  subject;
        std::string   name;
        std::optional<std::size_t> seat{};  ///< For its color
        std::optional<int>         net{};   ///< On the bets decided this session
        sf::FloatRect area{};
    };

    /// @name Modifiers
    /// @{
    void show(const StatsSubject& subject);
    void moveMouse(std::optional<sf::Vector2f> point) { mouse_ = point; }
    void press(const ShownTable& table, sf::Vector2f point);
    bool key(const ShownTable& table, char key);      ///< False when Escape has nothing to close
    void turn(int pages);                             ///< To another tab, round and round
    void step(const ShownTable& table, int entries);  ///< To another name, the same way
    /// @}

    /// @name Observers
    /// @{
    const StatsSubject& subject() const { return subject_; }
    Page page()    const { return page_; }
    bool allTime() const { return allTime_; }
    bool others()  const { return others_; }
    bool picking() const { return picking_; }
    std::vector<Entry> entries(const ShownTable& table) const;
    Menu menu(const ShownTable& table) const;         ///< Of those who are not at the table
    void draw(Canvas& canvas, const TableStyle& style, const ShownTable& table) const;
    static sf::FloatRect tabArea(Page page);
    static sf::FloatRect switchArea(bool allTime);
    sf::FloatRect        pickArea(const ShownTable& table) const;
    /// @}

private:
    StatsSubject subject_;
    Page         page_    = Page::Money;
    bool         allTime_ = false;
    bool         others_  = true;   ///< On the Money page too
    bool         picking_ = false;  ///< The menu is open
    std::optional<sf::Vector2f> mouse_;

    bool over(const sf::FloatRect& area) const
    {
        return mouse_ && !picking_ && area.contains(*mouse_);
    }
    sf::Vector2f menuCorner(const ShownTable& table) const;
    void pick(const ShownTable& table, char key);
    void drawEntries(Canvas& canvas, const TableStyle& style, const ShownTable& table) const;
    void drawTabs(Canvas& canvas, const TableStyle& style) const;
    void drawPage(Canvas& canvas, const TableStyle& style, const ShownTable& table) const;
};

/*-----------------------------------------------------------*//**

@class StatsScreen

@brief What is in the statistics window: whose they are at the left, the pages
       as tabs along the top, and the page.

@li The names are the table, the players at it in the order of the seats, and the
    last one that was picked from those who are not there.
@li The page and the switch between this session and all time stay when another
    name is chosen.
@li It draws from ShownTable, whose stats are those of the subject once the next
    copy has come. Until then the page says nothing.

It knows nothing about the window itself. See StatsWindow.

*/

} // namespace Gui

//----------------------------------------------------------------
