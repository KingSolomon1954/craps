//----------------------------------------------------------------
//
// File: HelpWindow.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/core/Browser.h>
#include <gui/core/DesktopWindow.h>
#include <gui/help/HelpScreen.h>
#include <filesystem>
#include <optional>
#include <string>

namespace Gui {

class HelpWindow
{
public:
    /// @name Lifecycle
    /// @{
    HelpWindow(const Fonts& fonts, const TableStyle& style, std::filesystem::path images,
               const std::string& settings);
    /// @}

    /// @name Modifiers
    /// @{
    void recall(const std::optional<DesktopPlace>& place) { window_.recall(place); }
    void open(HelpPage page, sf::Vector2i game);
    void expire() { window_.expire(); }
    void update(const ShownTable& table);         ///< Once in each frame
    /// @}

    /// @name Observers
    /// @{
    std::optional<DesktopPlace> place() const { return window_.place(); }
    /// @}

private:
    const TableStyle&          style_;
    std::filesystem::path      images_;
    HelpFacts                  facts_;
    DesktopWindow              window_;
    HelpScreen                 screen_;
    Browser                    browser_;
    std::optional<sf::Texture> logo_;      ///< Loaded when the window first opens

    void handle(const sf::Event& event);
    void carryOut(HelpScreen::Wants wants);
    void loadLogo();
};

/*-----------------------------------------------------------*//**

@class HelpWindow

@brief The help, in a DesktopWindow. It can stay beside the table during play.

@li It opens the web browser only when the user clicks a button that says so.
@li Without the logo the page about the game is just without it.

*/

} // namespace Gui

//----------------------------------------------------------------
