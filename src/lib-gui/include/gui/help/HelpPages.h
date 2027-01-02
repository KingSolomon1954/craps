//----------------------------------------------------------------
//
// File: HelpPages.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/draw/Canvas.h>
#include <gui/model/ShownTable.h>
#include <gui/style/TableStyle.h>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <optional>
#include <string>
#include <vector>

namespace Gui {

/// What the help tells about the program itself
struct HelpFacts
{
    std::string version;
    std::string built;
    std::string commit;
    std::string settings;       ///< The folder
    std::string details;        ///< All of it, to copy
    std::string guideAddress;
    std::string docsAddress;
};

/// What each page of the help window draws, right of the list. All points are in the design
/// units of the table.
namespace HelpPages {

constexpr sf::FloatRect body{{342.0f, 30.0f}, {1548.0f, 996.0f}};

/// A bet in the list of basic rules
struct Rule { std::string bet; std::string words; };
const std::vector<Rule>& rules();

/// What the house keeps of $100, on average. Nothing when the table has no such bet.
struct Share { std::string bet; double dollars; };
std::vector<Share> houseShares(const ShownTable& table);

constexpr sf::FloatRect openButton   {{375.0f, 250.0f}, {400.0f, 72.0f}};   ///< User Guide
constexpr sf::FloatRect copyButton   {{799.0f, 250.0f}, {280.0f, 72.0f}};
constexpr sf::FloatRect detailsButton{{1065.0f, 610.0f}, {330.0f, 66.0f}};  ///< About
constexpr sf::FloatRect docsButton   {{1419.0f, 610.0f}, {300.0f, 66.0f}};

void drawRound(Canvas& canvas, const TableStyle& style, const ShownTable& table);
void drawRules(Canvas& canvas, const TableStyle& style);
void drawFirstBet(Canvas& canvas, const TableStyle& style);
void drawWorthKnowing(Canvas& canvas, const TableStyle& style);
void drawUserGuide(Canvas& canvas, const TableStyle& style, const HelpFacts& facts,
                   std::optional<sf::Vector2f> mouse);

/// The picture is the logo, if there is one
void drawAbout(Canvas& canvas, const TableStyle& style, const HelpFacts& facts,
               const sf::Texture* picture, std::optional<sf::Vector2f> mouse);

} // namespace HelpPages

} // namespace Gui

//----------------------------------------------------------------
