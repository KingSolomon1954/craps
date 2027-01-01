//----------------------------------------------------------------
//
// File: HelpTest.cpp
//
//----------------------------------------------------------------

#include <gui/core/Browser.h>
#include <gui/help/HelpScreen.h>
#include <doctest/doctest.h>
#include <unistd.h>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>

using Gui::HelpPage;
using Gui::HelpScreen;
using Wants = HelpScreen::Wants;
namespace Pages = Gui::HelpPages;

//----------------------------------------------------------------

TEST_CASE("HelpScreen:the list of pages")
{
    HelpScreen screen;
    CHECK(screen.page() == HelpPage::Round);
    screen.step(-1);
    CHECK(screen.page() == HelpPage::About);                // Around
    screen.step(2);
    CHECK(screen.page() == HelpPage::Rules);
    CHECK(screen.press(HelpScreen::area(HelpPage::FirstBet).getCenter()) == Wants::Nothing);
    CHECK(screen.page() == HelpPage::FirstBet);
}

//----------------------------------------------------------------

TEST_CASE("HelpScreen:the buttons work only on their page")
{
    HelpScreen screen;
    CHECK(screen.press(Pages::openButton.getCenter()) == Wants::Nothing);
    screen.show(HelpPage::UserGuide);
    CHECK(screen.press(Pages::openButton.getCenter()) == Wants::OpenGuide);
    CHECK(screen.press(Pages::copyButton.getCenter()) == Wants::CopyGuide);
    screen.tell("Copied");
    screen.show(HelpPage::About);
    CHECK(screen.notice().empty());
    CHECK(screen.press(Pages::docsButton.getCenter()) == Wants::OpenDocs);
    CHECK(screen.press(Pages::detailsButton.getCenter()) == Wants::CopyDetails);
}

//----------------------------------------------------------------

TEST_CASE("HelpPages:what the house keeps is that of the table")
{
    Gui::ShownTable table;
    CHECK(Pages::houseShares(table).size() == 1);           // Odds are always fair
    Gui::ShownOffer field{.name = BetName::Field};
    field.stats.houseEdge = 0.055;
    table.offers.push_back(field);
    const auto shares = Pages::houseShares(table);
    REQUIRE(shares.size() == 2);
    CHECK(shares[0].dollars == 0.0);
    CHECK(shares[1].bet == "Field");
    CHECK(shares[1].dollars == doctest::Approx(5.5));
    CHECK(Pages::rules().size() == 10);
}

//----------------------------------------------------------------

TEST_CASE("Browser:nothing was started")
{
    Gui::Browser browser;
    CHECK_FALSE(browser.failed());
}

//----------------------------------------------------------------

TEST_CASE("Browser:starts xdg-open with the address")
{
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() /
                         ("gui-browser-" + std::to_string(getpid()));
    fs::create_directories(dir);
    const std::string before = std::getenv("PATH") ? std::getenv("PATH") : "";
    setenv("PATH", dir.c_str(), 1);
    Gui::Browser browser;
    CHECK_FALSE(browser.open("https://example.org/"));      // There is none

    const fs::path said = dir / "said";
    std::ofstream(dir / "xdg-open") << "#!/bin/sh\necho \"$1\" > " << said.string()
                                    << "\nexit 3\n";
    fs::permissions(dir / "xdg-open", fs::perms::owner_all);
    const std::string address = "https://example.org/?a=1&b=$HOME;x";
    CHECK(browser.open(address));
    bool failed = false;
    for (int i = 0; i < 500 && !failed; ++i)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        failed = browser.failed();
    }
    CHECK(failed);                                          // It ended with an error
    CHECK_FALSE(browser.failed());                          // Tells it once
    std::string line;
    std::ifstream in(said);
    std::getline(in, line);
    CHECK(line == address);                                 // No shell in between
    setenv("PATH", before.c_str(), 1);
    in.close();
    fs::remove_all(dir);
}

//----------------------------------------------------------------
