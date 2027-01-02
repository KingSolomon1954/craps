//----------------------------------------------------------------
//
// File: HelpScreen.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/help/HelpPage.h>
#include <gui/help/HelpPages.h>
#include <optional>
#include <string>

namespace Gui {

class HelpScreen
{
public:
    /// What is left to the caller
    enum class Wants { Nothing, OpenGuide, CopyGuide, OpenDocs, CopyDetails };

    /// @name Modifiers
    /// @{
    void  show(HelpPage page) { page_ = page; notice_.clear(); }
    void  step(int by);                            ///< Down the list, and around
    Wants press(sf::Vector2f point);
    void  moveMouse(std::optional<sf::Vector2f> point) { mouse_ = point; }
    void  tell(const std::string& words) { notice_ = words; }   ///< Until the page changes
    /// @}

    /// @name Observers
    /// @{
    HelpPage page() const { return page_; }
    const std::string& notice() const { return notice_; }
    static sf::FloatRect area(HelpPage page);      ///< In the list
    void draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
              const HelpFacts& facts, const sf::Texture* picture) const;
    /// @}

private:
    HelpPage                    page_ = HelpPage::Round;
    std::optional<sf::Vector2f> mouse_;
    std::string                 notice_;
};

/*-----------------------------------------------------------*//**

@class HelpScreen

@brief What the help window shows: a list of pages, and one of them.

@li The pages themselves are in HelpPages.
@li It opens no browser and copies nothing itself. press() tells what the user wants, and
    tell() shows how that went.

*/

} // namespace Gui

//----------------------------------------------------------------
