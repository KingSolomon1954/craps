//----------------------------------------------------------------
//
// File: gui-table-picture.cpp
//
//----------------------------------------------------------------

// Saves a picture of the GUI's table without opening a window. It still
// needs a display.
//
//   gui-table-picture <fonts folder> <file.png> [width height]

#include <gui/core/ScreenFit.h>
#include <gui/draw/Backdrop.h>
#include <gui/draw/Canvas.h>
#include <gui/style/Fonts.h>
#include <gui/table/TableScreen.h>
#include <SFML/Graphics.hpp>
#include <exception>
#include <iostream>
#include <string>

//----------------------------------------------------------------
//
// A table in play, with a long name and a large balance to see them fit.
//
static Gui::ShownTable
sample()
{
    Gui::ShownTable t;
    t.name    = "Las Vegas Strip";
    t.minBet  = 10;
    t.maxBet  = 2000;
    t.maxOdds = 5;
    t.point   = 9;
    t.rolls   = 112;
    t.die1    = 5;
    t.die2    = 4;
    for (unsigned n : {3u, 4u, 9u, 10u, 11u}) t.field[n] = {1, 1};
    t.field[2]  = {2, 1};
    t.field[12] = {3, 1};
    t.seats =
    {{
        Gui::ShownPlayer{.name = "Your Majesty", .balance = 31240, .net = 1240, .numBets = 5, .onTable = 1140},
        Gui::ShownPlayer{.name = "Unnamed", .balance = 30000, .isUser = true},
        Gui::ShownPlayer{.name = "Marcus", .balance = 29860, .net = -140, .numBets = 1, .onTable = 80},
        Gui::ShownPlayer{.name = "Queen Winnifred the Magnificent", .balance = 1234567890,
         .net = -1234567890, .numBets = 23, .onTable = 1234567, .isShooter = true},
        Gui::ShownPlayer{.name = "Paige", .balance = 30300, .net = 300, .numBets = 12, .onTable = 5210},
        std::nullopt
    }};
    return t;
}

//----------------------------------------------------------------

int
main(int argc, char* argv[])
{
    if (argc != 3 && argc != 5)
    {
        std::cerr << "Usage: gui-table-picture <fonts folder> <file.png>"
                     " [width height]\n";
        return 1;
    }
    try
    {
        sf::Vector2u size{1920u, 1080u};
        if (argc == 5)
        {
            size = {static_cast<unsigned>(std::stoul(argv[3])),
                    static_cast<unsigned>(std::stoul(argv[4]))};
        }
        const Gui::Fonts       fonts(argv[1]);
        const Gui::TableScreen table(Gui::TableStyle::royalBlue());
        sf::RenderTexture      picture(size);
        Gui::Backdrop          backdrop;

        auto paint = [&](sf::RenderTarget& target)
        {
            const Gui::ScreenFit fit(Gui::TableLayout::screen, target.getSize());
            target.setView(fit.view);
            target.clear(table.style().background);
            Gui::Canvas canvas(target, fonts, fit.scale);
            table.draw(canvas, sample());
        };

        sf::Clock clock;
        backdrop.draw(picture, paint);
        std::cout << "First frame "
                  << clock.restart().asMicroseconds() << " us, ";
        backdrop.draw(picture, paint);
        std::cout << "second " << clock.restart().asMicroseconds() << " us, ";
        backdrop.expire();
        backdrop.draw(picture, paint);
        std::cout << "after a change " << clock.restart().asMicroseconds() << " us\n";
        picture.display();
        return picture.getTexture().copyToImage().saveToFile(argv[2]) ? 0 : 1;
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << "\n";
        return 1;
    }
}

//----------------------------------------------------------------
