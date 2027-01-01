//----------------------------------------------------------------
//
// File: ReferencePages.cpp
//
//----------------------------------------------------------------

#include <gui/help/HelpPages.h>
#include <gui/stats/StatsParts.h>
#include <utility>

using namespace Gui;
using StatsParts::drawButton;
using StatsParts::drawCard;

//----------------------------------------------------------------

void
HelpPages::drawUserGuide(Canvas& canvas, const TableStyle& style, const HelpFacts& facts,
                         std::optional<sf::Vector2f> mouse)
{
    const float    left = body.position.x + 33.0f;
    const float    wide = body.size.x - 66.0f;
    const TextLook plain{Face::Text, 23.0f, style.white, Align::Left};
    const TextLook small{Face::Text, 21.0f, style.off, Align::Left};
    drawCard(canvas, style, {body.position, {body.size.x, 500.0f}}, "User Guide", "");
    canvas.paragraph("The User Guide is on the web. It explains players and tables, QuickBets, "
                     "AutoOdds, Undo, betting flags, statistics and the settings, with "
                     "examples.", {left, 130.0f}, plain, wide, 38.0f);
    drawButton(canvas, style, openButton, "Open in Web Browser", true,
               mouse && openButton.contains(*mouse));
    drawButton(canvas, style, copyButton, "Copy Address", false,
               mouse && copyButton.contains(*mouse));
    canvas.text(canvas.cutToFit(facts.guideAddress, plain, wide), {left, 380.0f}, plain);
    canvas.paragraph("The guide is about the console game so far, with its own keys and menus. "
                     "The bets, the players and the statistics are the same here.",
                     {left, 440.0f}, small, wide, 34.0f);
}

//----------------------------------------------------------------

void
HelpPages::drawAbout(Canvas& canvas, const TableStyle& style, const HelpFacts& facts,
                     const sf::Texture* picture, std::optional<sf::Vector2f> mouse)
{
    canvas.box(body, style.countBox, 15.0f);
    canvas.frame(body, style.gridLine, 2.0f, 15.0f);
    if (picture) canvas.picture(*picture, {{390.0f, 78.0f}, {600.0f, 600.0f}}, 56.0f);

    const float x    = detailsButton.position.x;
    const float wide = body.position.x + body.size.x - x - 30.0f;
    canvas.text("Royal Craps", {x, 146.0f}, {Face::Heading, 60.0f, style.gold, Align::Left});
    canvas.text("Version " + facts.version, {x, 206.0f},
                {Face::TextBold, 28.0f, style.white, Align::Left});
    canvas.paragraph("A craps game for Linux, with statistics for every bet, every number and "
                     "every session.", {x, 268.0f},
                     {Face::Text, 23.0f, style.white, Align::Left}, wide, 36.0f);
    float y = 376.0f;
    for (const auto& [name, words] : {std::pair<std::string, std::string>{"Built", facts.built},
                                      {"Commit", facts.commit},
                                      {"Settings", facts.settings},
                                      {"License", "MIT, free to use and share"}})
    {
        const TextLook look{Face::Text, 22.0f, style.white, Align::Left};
        canvas.text(name, {x, y}, {Face::Text, 22.0f, style.off, Align::Left});
        canvas.text(canvas.cutToFit(words, look, wide - 140.0f), {x + 140.0f, y}, look);
        y += 46.0f;
    }
    drawButton(canvas, style, detailsButton, "Copy Version Details", true,
               mouse && detailsButton.contains(*mouse));
    drawButton(canvas, style, docsButton, "Documentation", false,
               mouse && docsButton.contains(*mouse));

    const float left = 390.0f;
    canvas.text("Made with", {left, 776.0f}, {Face::TextBold, 23.0f, style.gold, Align::Left});
    canvas.text("SFML, yaml-cpp, cxxopts, fmt and rang, and the fonts Cinzel and Libre "
                "Baskerville", {left, 820.0f}, {Face::Text, 22.0f, style.white, Align::Left});
    canvas.text("Their licenses are in the documentation.", {left, 860.0f},
                {Face::Text, 21.0f, style.off, Align::Left});
}

//----------------------------------------------------------------
