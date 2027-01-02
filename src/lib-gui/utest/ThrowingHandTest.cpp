//----------------------------------------------------------------
//
// File: ThrowingHandTest.cpp
//
//----------------------------------------------------------------

#include <gui/animation/DiceShow.h>
#include <gui/core/GuiMemory.h>
#include <gui/table/BetMaker.h>
#include <doctest/doctest.h>
#include <unistd.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <ranges>
#include <set>
#include <string>

using Gui::BetMaker;
using Gui::DiceShow;
using Gui::GuiMemory;
using Gui::HandLook;
using Gui::HandMotion;
using Gui::PlayerHands;
using Gui::ShownTable;
using Gui::SkinTone;
using Gui::ThrowStyle;

namespace {

constexpr auto lenny = "e7fcde92-7a5a-4e8e-a565-5a42bcb40c14";

//----------------------------------------------------------------

ShownTable
tableOf(const std::vector<std::string>& ids)
{
    ShownTable table;
    table.name = "Strip";
    for (std::size_t i = 0; i < ids.size(); ++i)
    {
        table.seats[i] = Gui::ShownPlayer{.name = ids[i], .id = ids[i]};
    }
    return table;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("PlayerHands:six players have six styles, and keep them")
{
    PlayerHands hands;
    hands.meet(tableOf({"a", "b", lenny, "c", "d", "e"}));
    CHECK((hands.lookOf(lenny).style == ThrowStyle::WallSmacker));
    std::set<ThrowStyle> styles;
    std::set<SkinTone>   skins;
    for (const auto& [player, look] : hands.all())
    {
        styles.insert(look.style);
        skins.insert(look.skin);
    }
    CHECK(styles.size() == 6);
    CHECK(skins.size()  == 3);

    const PlayerHands::Looks before = hands.all();
    hands.meet(tableOf({"e", "new", "a"}));                 // Other seats
    CHECK(hands.all().size() == 7);
    for (const auto& [player, look] : before) CHECK((hands.lookOf(player) == look));
    CHECK((hands.lookOf("new").style != hands.lookOf("a").style));
    CHECK((hands.lookOf("new").style != hands.lookOf("e").style));

    hands.set("a", {ThrowStyle::Lob, SkinTone::Dark});
    hands.meet(tableOf({"a"}));
    CHECK((hands.lookOf("a") == HandLook{ThrowStyle::Lob, SkinTone::Dark}));
}

//----------------------------------------------------------------

TEST_CASE("PlayerHands:the names of styles and skin tones lead back to them")
{
    for (ThrowStyle style : Gui::throwStyles) CHECK((Gui::styleCalled(wordsFor(style)) == style));
    for (SkinTone skin : Gui::skinTones)      CHECK((Gui::skinCalled(wordsFor(skin)) == skin));
    CHECK_FALSE(Gui::styleCalled("Juggler"));
    CHECK_FALSE(Gui::skinCalled(""));
}

//----------------------------------------------------------------

TEST_CASE("HandMotion:moves without a jump, above the felt")
{
    for (const auto& [style, seat] : std::views::cartesian_product(Gui::throwStyles,
                                                                   std::views::iota(0u, 6u)))
    {
        const HandMotion hand(style, seat);
        CAPTURE(std::string(wordsFor(style)));
        float lowest = 1.0f;
        CAPTURE(seat);
        CHECK(hand.release() > 0.5f);
        CHECK(hand.length() > hand.release() + 0.5f);
        const auto dice = hand.diceAt(hand.release());
        CHECK(dice[0].x <= dice[1].x);
        CHECK(dice[0].y < 1.5f);                            // It lets go before the wall
        CHECK(std::abs(dice[0].x) < 5.0f);                  // In sight

        constexpr float step = 0.005f;
        auto last = hand.at(0.0f);
        for (float t = step; t < hand.length(); t += step)
        {
            const auto now = hand.at(t);
            for (std::size_t finger = 0; finger < now.fingers.size(); ++finger)
            {
                const auto& tip = now.fingers[finger].joints[3].middle;
                REQUIRE((tip - last.fingers[finger].joints[3].middle).length() < 0.35f);
                if (t < hand.release() + 0.2f) lowest = std::min(lowest, tip.z);
            }
            last = now;
        }
        CHECK(lowest > 0.25f);                              // A finger is round
    }
}

//----------------------------------------------------------------

TEST_CASE("DiceShow:the dice go from the hand into the air without a jump")
{
    for (const auto& [style, seat] : std::views::cartesian_product(Gui::throwStyles,
                                                                   std::views::iota(0u, 6u)))
    {
        ShownTable shown;
        shown.name  = "Strip";
        shown.seats[seat] = Gui::ShownPlayer{.name = "Lou", .id = "lou", .isShooter = true};
        ShownTable newer = shown;
        newer.rolls = 1;
        newer.history.push_back({5, 1});
        newer.animationSpeed = Ctrl::AnimationSpeed::Normal;
        PlayerHands hands;
        hands.set("lou", {style, SkinTone::Dark});
        DiceShow show;
        REQUIRE(show.hold(shown, newer, hands));

        const float release = HandMotion(style, seat).release();
        const auto  before  = show.pictureAt(release - 0.001f);
        const auto  after   = show.pictureAt(release + 0.001f);
        CHECK(before.held);
        CHECK_FALSE(after.held);
        CHECK(before.seat == seat);
        CHECK((before.skin == SkinTone::Dark));
        REQUIRE(after.hand);
        for (std::size_t die = 0; die < 2; ++die)
        {
            CHECK((before.dice[die].middle - after.dice[die].middle).length() < 0.15f);
            const sf::Vector3f side{1.0f, 0.0f, 0.0f};
            CHECK((before.dice[die].turn(side) - after.dice[die].turn(side)).length() < 0.15f);
        }
        CHECK_FALSE(show.landedAfter(release + 0.3f));
        CHECK(show.landedAfter(release + 1.2f));
        CHECK_FALSE(show.pictureAt(release + 1.2f).hand);    // Gone

        show.skip();
        CHECK(show.landedAfter(0.1f));
        CHECK_FALSE(show.pictureAt(0.1f).hand);
        CHECK_FALSE(show.pictureAt(0.1f).held);
    }
}

//----------------------------------------------------------------

TEST_CASE("BetMaker:the user's choice of a hand is there in the next game")
{
    ShownTable table = tableOf({lenny, "me"});
    table.userId = "me";
    BetMaker maker(Gui::TableStyle::royalBlue());
    maker.tableChanged({}, table);
    for (char key : {'g', 'h', 'b', '3'}) (void) maker.key(table, key);
    const GuiMemory memory = maker.memory();
    CHECK((memory.hands.at("me") == HandLook{ThrowStyle::Backhand, SkinTone::Dark}));
    CHECK((memory.hands.at(lenny).style == ThrowStyle::WallSmacker));

    const std::filesystem::path dir = std::filesystem::temp_directory_path() /
                                      ("royalcraps-hands-" + std::to_string(getpid()));
    std::filesystem::create_directories(dir);
    memory.save(dir);
    CHECK((GuiMemory::load(dir).hands == memory.hands));
    std::ofstream(dir / GuiMemory::fileName)
        << "settings: {betTips: true}\nhands: {a: {style: Juggler, skin: Dark}, b: 7,"
           " c: {style: High Lob, skin: Light}, d: {style: [], skin: Dark}}\n";
    const GuiMemory part = GuiMemory::load(dir);
    CHECK(part.hands.size() == 1);
    CHECK((part.hands.at("c").style == ThrowStyle::Lob));
    std::ofstream(dir / GuiMemory::fileName) << "settings: {betTips: false}\n";    // Older
    CHECK(GuiMemory::load(dir).hands.empty());
    CHECK_FALSE(GuiMemory::load(dir).betTips);
    std::filesystem::remove_all(dir);
}

//----------------------------------------------------------------
