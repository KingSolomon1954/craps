//----------------------------------------------------------------
//
// File: HelpText.cpp
//
//----------------------------------------------------------------

#include <cui/core/HelpText.h>

using namespace Cui;

//----------------------------------------------------------------
//
// DialogMessage word wraps, strips leading spaces and keeps
// blank lines. Each paragraph is one line of source here.
//
std::string
HelpText::quickStart()
{
    return
        "THE GAME\n"
        "\n"
        "The game of Craps is all about repeating numbers before a 7 is "
        "rolled. A round starts with the shooter's come out roll. A 7 or 11 wins the "
        "Pass Line. A 2, 3 or 12 (craps) loses it. Any other number becomes "
        "the point.\n"
        "\n"
        "The shooter then rolls until the point comes again, and the Pass "
        "Line wins, or a 7 comes first (seven out), and the Pass Line loses. "
        "Then a new round starts. Don't Pass is the opposite, except that a "
        "12 on the come out roll is a push.\n"
        "\n"
        "Good first bets are the Pass Line or Don't Pass. Once a point is "
        "set, add Odds. Odds pay true odds, so the house has no edge on "
        "them. The one-roll bets in the middle of the table, such as Any 7, "
        "Horn and World, cost the most over time.\n"
        "\n"
        "ROYAL CRAPS\n"
        "\n"
        "1. Press b for the Betting Menu. Then p for the Pass Line.\n"
        "2. Enter an amount and press enter.\n"
        "3. Press r to roll the dice.\n"
        "4. Once there is a point, press o to add Odds to your line bets.\n"
        "5. Read the Message Area, bottom left, for what happened.\n"
        "\n"
        "Each bet's screen shows its payout and house edge before you bet.\n"
        "Press u to take back your last bet before rolling. Press S for\n"
        "statistics and H for more help.";
}

//----------------------------------------------------------------

std::string
HelpText::keys()
{
    return
        "ON THE TABLE\n"
        "\n"
        "C Control   B Betting   V View   S Stats   H Help   Q Quit\n"
        "Capital letters open the menus along the bottom of the screen.\n"
        "b by itself shows the Betting Menu again.\n"
        "Up/Down, Page Up/Page Down, Home, End scroll the Message Area.\n"
        "\n"
        "BETTING MENU\n"
        "\n"
        "p Pass Line, c Come, d Dont Pass, k Dont Come, o Odds, l Place,\n"
        "h Hardways, f Field, i Buy, y Lay, e C&E, a Any Craps, 7 Any 7,\n"
        "1 Any 7/11, n Horn, w World, g Bet Flags, q QuickBets,\n"
        "x Remove Bets, u Undo Last, r Roll Dice, R Roll History.\n"
        "\n"
        "ENTERING AN AMOUNT\n"
        "\n"
        "Type the amount and press enter. q sets or adds a QuickBet. a sets\n"
        "or unsets AutoOdds, on Odds bets only.\n"
        "\n"
        "EVERYWHERE\n"
        "\n"
        "Esc or . closes the menu or dialog that is on top and goes back one\n"
        "step. Keys shown in [brackets] are the keys to press.\n"
        "\n"
        "STATISTICS SCREENS\n"
        "\n"
        "Tab switches Session and All-Time. n and p change the subject.\n"
        "Left/Right change pages. Up/Down, Page Up/Page Down scroll.";
}

//----------------------------------------------------------------

std::string
HelpText::userGuide()
{
    return
        "The User Guide explains the game, the menus, bets, QuickBets, "
        "AutoOdds, Undo, Statistics and configuration, with examples.\n"
        "\n"
        "Open this address in a web browser:\n"
        "\n" +
        std::string(UserGuideUrl) + "\n"
        "\n"
        "The rest of the documentation is at:\n"
        "\n" +
        std::string(WebsiteUrl);
}

//----------------------------------------------------------------

std::string
HelpText::about(const std::string& versionInfo)
{
    return
        versionInfo + "\n"
        "\n"
        "A craps game for the Linux terminal.\n"
        "\n"
        "Documentation:\n" +
        std::string(WebsiteUrl) + "\n"
        "\n"
        "Run with --version for build information and --help for the\n"
        "command line options.";
}

//----------------------------------------------------------------
