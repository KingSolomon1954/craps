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
            table.draw(canvas);
        };

        sf::Clock clock;
        backdrop.draw(picture, paint);
        std::cout << "First frame "
                  << clock.restart().asMicroseconds() << " us, ";
        backdrop.draw(picture, paint);
        std::cout << "second " << clock.restart().asMicroseconds() << " us\n";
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
