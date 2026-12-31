//----------------------------------------------------------------
//
// File: gui-table-picture.cpp
//
//----------------------------------------------------------------

// Saves a picture of the GUI's table without opening a window. It still
// needs a display.
//
//   gui-table-picture <fonts folder> <file.png>
//                     [width height [mouse-x mouse-y chips [keys]]]
//
// The mouse is in design units. The chips are how many of $5 to pick. The keys
// are pressed at the end, such as v for the progressive bets. M is the right
// button instead.

#include <gui/core/ScreenFit.h>
#include <gui/draw/Backdrop.h>
#include <gui/draw/Canvas.h>
#include <gui/style/Fonts.h>
#include <gui/table/BetMaker.h>
#include <gui/table/TableScreen.h>
#include <craps/CrapsTable.h>
#include <craps/TableConfig.h>
#include <SFML/Graphics.hpp>
#include <exception>
#include <iostream>
#include <string>
#include <vector>

//----------------------------------------------------------------

static std::vector<Gui::ShownLadder>
standardLadders()
{
    Craps::TableConfig config;
    config.maxSessions    = 50;
    config.maxRecentRolls = 25;
    return Gui::copyTable(Craps::CrapsTable("Sample", config), "").ladders;
}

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
        Gui::ShownPlayer{.name = "Your Majesty", .balance = 31240, .net = 1240, .numBets = 5, .onTable = 1140,
                         .won = 22, .lost = 45, .lastWon = 300, .lastLost = 180},
        Gui::ShownPlayer{.name = "Unnamed", .balance = 30000, .isUser = true},
        Gui::ShownPlayer{.name = "Marcus", .balance = 29860, .net = -140, .numBets = 1, .onTable = 80},
        Gui::ShownPlayer{.name = "Queen Winnifred the Magnificent", .balance = 1234567890,
         .net = -1234567890, .numBets = 23, .onTable = 1234567, .isShooter = true},
        Gui::ShownPlayer{.name = "Paige", .balance = 30300, .net = 300, .numBets = 12, .onTable = 5210},
        std::nullopt
    }};
    t.seats[0]->bets = {{BetName::PassLine, 0, 5, 25}, {BetName::Come, 5, 5, 25},
                        {BetName::Place, 6, 6}, {BetName::Place, 8, 6},
                        {BetName::Field, 0, 5}, {BetName::Hardway, 6, 5}};
    t.seats[1]->bets = {{BetName::PassLine, 0, 25, 25}, {BetName::Lay, 10, 26},
                        {BetName::Place, 6, 30}, {BetName::Place, 8, 30},
                        {BetName::Place, 5, 25}, {BetName::Buy, 4, 25},
                        {BetName::Come, 0, 10}, {BetName::CandE, 0, 6}};
    t.seats[2]->bets = {{BetName::PassLine, 0, 25, 100}, {BetName::Come, 5, 25, 25},
                        {BetName::Buy, 4, 100}, {BetName::Buy, 10, 100},
                        {BetName::Hardway, 8, 25}};
    // One of each, to see that every location has room
    const Gui::TableLayout layout;
    for (std::size_t i = 0; i < layout.spots().size(); ++i)
    {
        const Gui::TableSpot& spot = layout.spots()[i];
        const bool odds = spot.isResting() || spot.bet == BetName::PassLine ||
                          spot.bet == BetName::DontPass;
        t.seats[3]->bets.push_back({spot.bet, spot.number, i % 2 ? 1u : 500u,
                                    odds ? 50u : 0u});
    }
    t.seats[4]->bets = {{BetName::DontPass, 0, 100, 100}, {BetName::DontCome, 9, 25, 100},
                        {BetName::DontCome, 0, 25}, {BetName::Lay, 4, 100},
                        {BetName::Lay, 10, 100}, {BetName::World, 0, 5}};
    t.offers =
    {
        {.name = BetName::Come, .number = 5, .point = 5, .odds = true, .minimum = 2,
         .maximum = 50, .multiple = 2, .current = 24, .lastFill = 50, .pays = {3, 2}},
        {.name = BetName::Place, .number = 6, .point = 6, .minimum = 12,
         .maximum = 1998, .multiple = 6, .current = 30, .lastFill = 30, .pays = {7, 6}},
        {.name = BetName::DontPass, .whyNot = "A Don't Pass bet is not allowed after "
         "the point is established. Use a Don't Come bet instead.", .minimum = 10,
         .maximum = 2000, .pays = {1, 1}},
        {.name = BetName::World, .minimum = 5, .maximum = 1000, .multiple = 5}
    };
    t.house = {.net = -845, .numBets = 41, .onTable = 1236430, .lastIn = 120,
               .lastOut = 100, .won = 74, .lost = 42};
    t.seats[0]->numProgressive = 2;
    t.seats[0]->progressive    = 30;
    t.seats[3]->numProgressive = 13;
    t.seats[3]->progressive    = 1234567;
    using Kind = Craps::ProgressiveKind;
    t.ladders = standardLadders();
    t.seats[0]->progressives =
        {{.kind = Kind::PassLineRun, .wager = 10, .count = 4, .hits = {6, 8, 4, 9},
          .paysNow = 1100, .winsNow = 110, .nextCount = 5, .nextPays = 2900,
          .bonus = 71000},
         {.kind = Kind::PlaceRun, .number = 6, .wager = 20, .count = 1, .hits = {6}}};
    for (const Gui::ShownLadder& ladder : t.ladders)  // Every place in a box
    {
        const unsigned count = ladder.tiers.front().count;
        t.seats[3]->progressives.push_back({.kind = ladder.kind, .number = ladder.number,
                                            .wager = 5, .count = count});
        t.seats[4]->progressives.push_back({.kind = ladder.kind, .number = ladder.number,
                                            .wager = 5});
        t.seats[2]->progressives.push_back({.kind = ladder.kind, .number = ladder.number,
                                            .wager = 5, .count = count});
    }
    using What = Gui::ShownRoll::What;
    t.history = {{3, 1}, {2, 6}, {4, 5, What::Point}, {5, 6}};  // The shooter now
    for (int i = 0; i < 16; ++i)
    {
        for (Gui::ShownRoll r : {Gui::ShownRoll{5, 4, What::Point},
                                 Gui::ShownRoll{6, 6, What::Plain},
                                 Gui::ShownRoll{3, 4, What::SevenOut},
                                 Gui::ShownRoll{2, 2, What::Point},
                                 Gui::ShownRoll{6, 4, What::Winner},
                                 Gui::ShownRoll{5, 6, What::Plain},
                                 Gui::ShownRoll{5, 5, What::Point}})
        {
            t.history.push_back(r);
        }
    }
    return t;
}

//----------------------------------------------------------------

int
main(int argc, char* argv[])
{
    if (argc != 3 && argc != 5 && argc != 8 && argc != 9)
    {
        std::cerr << "Usage: gui-table-picture <fonts folder> <file.png>"
                     " [width height [mouse-x mouse-y chips [keys]]]\n";
        return 1;
    }
    try
    {
        sf::Vector2u size{1920u, 1080u};
        if (argc >= 5)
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

        Gui::BetMaker maker(table.style());
        if (argc >= 8)
        {
            maker.moveMouse(sf::Vector2f{std::stof(argv[5]), std::stof(argv[6])});
            for (int i = std::stoi(argv[7]); i > 0; --i)
            {
                (void) maker.press({}, Gui::ChipStrip::chipCenter(1));
            }
            if (argc == 8) maker.tell({"Took down your $10 Place 6 bet"});
            else for (char key : std::string(argv[8]))
            {
                if (key == 'M') maker.pressRight({}, {std::stof(argv[5]), std::stof(argv[6])});
                else            (void) maker.key({}, key);
            }
        }
        const Gui::ScreenFit fit(Gui::TableLayout::screen, picture.getSize());
        picture.setView(fit.view);
        Gui::Canvas canvas(picture, fonts, fit.scale);
        const Gui::ShownTable shown = sample();
        maker.draw(canvas, shown);
        backdrop.draw(picture, paint);  // Again, now that the letters are made
        clock.restart();
        maker.draw(canvas, shown);
        std::cout << "The strip and tip " << clock.restart().asMicroseconds() << " us\n";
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
