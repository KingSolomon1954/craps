//----------------------------------------------------------------
//
// File: GuiMemoryTest.cpp
//
//----------------------------------------------------------------

#include <gui/core/GuiMemory.h>
#include <gui/table/BetMaker.h>
#include <doctest/doctest.h>
#include <unistd.h>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

using Gui::GuiMemory;
namespace fs = std::filesystem;

namespace {

struct Folder
{
    fs::path dir = fs::temp_directory_path() /
                   ("royalcraps-gui-memory-" + std::to_string(getpid()));

    Folder()  { fs::create_directories(dir); }
    ~Folder() { std::error_code ignore; fs::remove_all(dir, ignore); }
    Folder(const Folder&) = delete;
    Folder& operator=(const Folder&) = delete;

    GuiMemory with(const std::string& text) const
    {
        std::ofstream(dir / GuiMemory::fileName) << text;
        return GuiMemory::load(dir);
    }
};

} // namespace

//----------------------------------------------------------------

TEST_CASE("GuiMemory:the next game has the window's place and the check box back")
{
    const Folder folder;
    Gui::BetMaker first(Gui::TableStyle::royalBlue());
    first.recall(GuiMemory::load(folder.dir));             // Nothing yet
    CHECK(first.tipsOn());
    CHECK_FALSE(first.progressiveWindow().isOpen());

    first.recall({.betTips = false, .diceStay = 3.5f, .progressive = Gui::WindowPlace{{30.0f, 40.5f}, 0.75f},
                  .deepRolls = Gui::WindowPlace{{70.0f, 80.0f}, 1.25f}});
    first.memory().save(folder.dir);
    Gui::BetMaker second(Gui::TableStyle::royalBlue());
    second.recall(GuiMemory::load(folder.dir));
    CHECK_FALSE(second.tipsOn());
    CHECK(second.memory().diceStay == 3.5f);
    const Gui::WindowPlace& place = second.progressiveWindow().place();
    CHECK(place.corner == sf::Vector2f{30.0f, 40.5f});
    CHECK(place.scale  == 0.75f);
    CHECK(second.deepRollsWindow().place().corner == sf::Vector2f{70.0f, 80.0f});
    CHECK(second.deepRollsWindow().place().scale  == 1.25f);
    CHECK_FALSE(second.progressiveWindow().isOpen());     // A new session

    CHECK_THROWS_AS(first.memory().save(folder.dir / "none"), std::runtime_error);
}

//----------------------------------------------------------------

TEST_CASE("GuiMemory:a file that makes no sense is no file")
{
    const Folder folder;
    CHECK(folder.with("{{{").betTips);
    CHECK(folder.with("").betTips);
    CHECK(folder.with("formatVersion: 99\nsettings: {betTips: false}\n").betTips);
    CHECK(folder.with("settings: {betTips: maybe}\n").betTips);
    CHECK(folder.with("settings: {betTips: true}\n").diceStay    == 2.0f);   // An older file
    CHECK(folder.with("settings: {diceStay: long}\n").diceStay   == 2.0f);
    CHECK(folder.with("settings: {diceStay: .nan}\n").diceStay   == 2.0f);
    CHECK(folder.with("settings: {diceStay: 2.5}\n").diceStay    == 2.5f);

    const GuiMemory part = folder.with("settings: {betTips: false}\n"
        "windows: {progressive: {x: .nan, y: 1, scale: 1}}\n");
    CHECK_FALSE(part.betTips);
    CHECK_FALSE(part.progressive);
    CHECK_FALSE(folder.with("settings: {}\nwindows: {progressive: {x: 5}}\n").progressive);
    CHECK_FALSE(folder.with("settings: {}\nwindows: 7\n").progressive);

    CHECK_FALSE(folder.with("settings: {}\nwindows: {statistics: {x: 5, y: 5, width: 0,"
                            " height: 720}}\n").statistics);
    GuiMemory beside;
    beside.statistics = Gui::DesktopPlace{{-1300, 90}, {1280u, 720u}};
    beside.save(folder.dir);
    const GuiMemory again = GuiMemory::load(folder.dir);
    REQUIRE(again.statistics);
    CHECK(again.statistics->corner == sf::Vector2i{-1300, 90});
    CHECK(again.statistics->size   == sf::Vector2u{1280u, 720u});
}

//----------------------------------------------------------------
