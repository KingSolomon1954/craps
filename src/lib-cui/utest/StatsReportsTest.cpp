//----------------------------------------------------------------
//
// File: StatsReportsTest.cpp
//
//----------------------------------------------------------------

#include <doctest/doctest.h>
#include <cui/core/StatsFormat.h>
#include <cui/core/StatsReports.h>

using namespace Cui;
namespace F = Cui::StatsFormat;

namespace {

Ctrl::TableStatsSnapshot
tableSnapshot()
{
    Ctrl::TableStatsSnapshot s;
    auto& rs = s.alltime.rollStats;
    rs.numRolls = 200;
    rs.numPointsEstablished = 40;
    rs.comeOutRolls.count_  = 80;
    rs.pointRolls.count_    = 120;
    rs.sevenOuts.count_     = 10;
    rs.sevensOnComeOutRoll.count_   = 12;
    rs.elevensOnComeOutRoll.count_  = 8;
    rs.twosOnComeOutRoll.count_     = 2;
    rs.threesOnComeOutRoll.count_   = 4;
    rs.twelvesOnComeOutRoll.count_  = 2;
    rs.passPntCnts[6].wins.count_   = 5;
    rs.passPntCnts[8].wins.count_   = 7;

    auto& bs = s.alltime.betStats;
    bs.totNumBetsAllBets  = 50;
    bs.totAmtAllBets      = 1000;
    bs.totAmtWinsAllBets  = 300;
    bs.totAmtLoseAllBets  = 450;
    bs.maxAmtBetOneBet    = 100;
    bs.maxAmtWinOneBet    = 70;
    bs.maxAmtLoseOneBet   = 90;
    return s;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("Table overview all-time numbers")
{
    auto out = StatsReports::tableOverview(tableSnapshot(), StatsView::AllTime);

    CHECK(out.valueOf("Rolls")               == "200");
    CHECK(out.valueOf("Hands (seven-outs)")  == "10");
    CHECK(out.valueOf("Rolls per hand")      == "20.0");
    CHECK(out.valueOf("Come out rolls")      == "80");
    CHECK(out.valueOf("Point rolls")         == "120");
    CHECK(out.valueOf("Points made")         == "12");
    CHECK(out.valueOf("Share of points made") == "30.0%");
    CHECK(out.valueOf("Naturals (7, 11)")    == "20");
    CHECK(out.valueOf("Craps (2, 3, 12)")    == "8");
    CHECK(out.valueOf("Bets decided")        == "50");
    CHECK(out.valueOf("Amount wagered")      == "$1,000");
    CHECK(out.valueOf("Won by players")      == "$300");
    CHECK(out.valueOf("Lost by players")     == "$450");
    CHECK(out.valueOf("Table result")        == "+$150");
    CHECK(out.valueOf("Biggest bet")         == "$100");
}

TEST_CASE("Table overview averages")
{
    auto snap = tableSnapshot();
    snap.alltime.betStats.totNumWinsAllBets = 20;
    snap.alltime.betStats.totNumLoseAllBets = 30;
    auto out = StatsReports::tableOverview(snap, StatsView::AllTime);

    CHECK(out.valueOf("Points made per hand")     == "1.2");
    CHECK(out.valueOf("Average bet")              == "$20.00");
    CHECK(out.valueOf("Average win")              == "$15.00");
    CHECK(out.valueOf("Average loss")             == "$15.00");
    CHECK(out.valueOf("Table hold (of wagered)")  == "+15.0%");
}

TEST_CASE("Table overview shows a table loss as negative")
{
    auto snap = tableSnapshot();
    snap.alltime.betStats.totAmtWinsAllBets = 700;
    auto out = StatsReports::tableOverview(snap, StatsView::AllTime);
    CHECK(out.valueOf("Table result") == "-$250");
}

TEST_CASE("Table overview session view reads the session statistics")
{
    auto snap = tableSnapshot();
    snap.session.rollStats.numRolls = 30;
    auto out = StatsReports::tableOverview(snap, StatsView::Session);
    CHECK(out.valueOf("Rolls") == "30");
}

TEST_CASE("Table overview shows dashes when nothing is recorded")
{
    Ctrl::TableStatsSnapshot empty;
    auto out = StatsReports::tableOverview(empty, StatsView::AllTime);

    CHECK(out.valueOf("Rolls")          == F::Dash);
    CHECK(out.valueOf("Rolls per hand") == F::Dash);
    CHECK(out.valueOf("Table result")   == F::Dash);
    CHECK(out.valueOf("Amount wagered") == F::Dash);
}

TEST_CASE("Table overview from a file has a note in the session view only")
{
    auto snap = tableSnapshot();
    snap.fromFile = true;

    auto session = StatsReports::tableOverview(snap, StatsView::Session);
    REQUIRE(session.size() > 0);
    CHECK(session.lines()[0].kind == StatsLine::Kind::Note);

    auto alltime = StatsReports::tableOverview(snap, StatsView::AllTime);
    CHECK(alltime.lines()[0].kind != StatsLine::Kind::Note);
}

TEST_CASE("Table overview all-time view lists sessions and session view does not")
{
    auto snap = tableSnapshot();
    auto alltime = StatsReports::tableOverview(snap, StatsView::AllTime);
    auto session = StatsReports::tableOverview(snap, StatsView::Session);

    CHECK(alltime.valueOf("Sessions played") == F::Dash);   // None yet
    CHECK(session.valueOf("Sessions played").empty());
}

//----------------------------------------------------------------

TEST_CASE("Player overview numbers")
{
    Ctrl::PlayerStatsSnapshot snap;
    auto& bs = snap.alltime.betStats;
    bs.totNumBetsAllBets = 20;
    bs.totNumWinsAllBets = 8;
    bs.totNumLoseAllBets = 12;
    bs.totAmtAllBets     = 500;
    bs.totAmtWinsAllBets = 260;
    bs.totAmtLoseAllBets = 200;
    bs.maxAmtBetOneBet   = 50;
    bs.maxAmtWinOneBet   = 60;
    bs.maxAmtLoseOneBet  = 45;

    auto out = StatsReports::playerOverview(snap, StatsView::AllTime);

    CHECK(out.valueOf("Net result")      == "+$60");
    CHECK(out.valueOf("Bets decided")    == "20");
    CHECK(out.valueOf("Bets won")        == "8");
    CHECK(out.valueOf("Bets lost")       == "12");
    CHECK(out.valueOf("Win rate")        == "40.0%");
    CHECK(out.valueOf("Amount wagered")  == "$500");
    CHECK(out.valueOf("Total won")       == "$260");
    CHECK(out.valueOf("Total lost")      == "$200");
    CHECK(out.valueOf("Biggest bet")     == "$50");
    CHECK(out.valueOf("Biggest win")     == "$60");
    CHECK(out.valueOf("Biggest loss")    == "$45");
}

TEST_CASE("Player overview averages")
{
    Ctrl::PlayerStatsSnapshot snap;
    auto& bs = snap.alltime.betStats;
    bs.totNumBetsAllBets = 20;
    bs.totNumWinsAllBets = 8;
    bs.totNumLoseAllBets = 12;
    bs.totAmtAllBets     = 500;
    bs.totAmtWinsAllBets = 260;
    bs.totAmtLoseAllBets = 200;

    auto out = StatsReports::playerOverview(snap, StatsView::AllTime);
    CHECK(out.valueOf("Average bet")        == "$25.00");
    CHECK(out.valueOf("Average win")        == "$32.50");
    CHECK(out.valueOf("Average loss")       == "$16.67");
    CHECK(out.valueOf("Return on wagered")  == "+12.0%");
}

TEST_CASE("Player overview net result is negative when losing")
{
    Ctrl::PlayerStatsSnapshot snap;
    snap.alltime.betStats.totNumBetsAllBets = 3;
    snap.alltime.betStats.totAmtWinsAllBets = 10;
    snap.alltime.betStats.totAmtLoseAllBets = 85;

    auto out = StatsReports::playerOverview(snap, StatsView::AllTime);
    CHECK(out.valueOf("Net result") == "-$75");
}

TEST_CASE("Player overview with nothing recorded shows dashes")
{
    Ctrl::PlayerStatsSnapshot snap;
    auto out = StatsReports::playerOverview(snap, StatsView::Session);

    CHECK(out.valueOf("Net result") == F::Dash);
    CHECK(out.valueOf("Win rate")   == F::Dash);
}

TEST_CASE("Player overview of a player not in play says so in the session view")
{
    Ctrl::PlayerStatsSnapshot snap;
    snap.fromFile = true;

    auto out = StatsReports::playerOverview(snap, StatsView::Session);
    REQUIRE(out.size() > 0);
    CHECK(out.lines()[0].kind == StatsLine::Kind::Note);
}

//----------------------------------------------------------------

TEST_CASE("Table dice graph rows")
{
    Ctrl::TableStatsSnapshot snap;
    auto& rs = snap.alltime.rollStats;
    rs.numberCounts[2].count_ = 10;
    rs.numberCounts[6].count_ = 40;
    rs.numberCounts[7].count_ = 60;
    rs.pointNumberCounts[8].count_ = 5;

    auto out = StatsReports::tableDice(snap, StatsView::AllTime);
    auto left  = out.leftBars();
    auto right = out.rightBars();

    REQUIRE(left.size()  == 11);
    REQUIRE(right.size() == 11);

    CHECK(left[0].label    == "2");
    CHECK(left[0].count    == "10");
    CHECK(left[0].expected == "2.8%");

    CHECK(left[5].label    == "7");
    CHECK(left[5].count    == "60");
    CHECK(left[5].share    == "54.5%");        // 60 of 110
    CHECK(left[5].expected == "16.7%");
    CHECK(left[5].fraction == doctest::Approx(1.0));
    CHECK(left[4].fraction == doctest::Approx(40.0 / 60.0));
    CHECK(left[1].count    == F::Dash);        // Nothing rolled
    CHECK(left[1].fraction == doctest::Approx(0.0));

    CHECK(right[6].label    == "8");
    CHECK(right[6].count    == "5");
    CHECK(right[6].fraction == doctest::Approx(1.0));
}

TEST_CASE("Table dice shows the number of rolls and column heads")
{
    Ctrl::TableStatsSnapshot snap;
    snap.alltime.rollStats.numberCounts[7].count_ = 60;
    snap.alltime.rollStats.numberCounts[6].count_ = 50;
    snap.alltime.rollStats.pointNumberCounts[8].count_ = 5;

    auto out = StatsReports::tableDice(snap, StatsView::AllTime);

    auto titles = out.row("All Rolls (110)");
    REQUIRE(titles.size() == 2);
    CHECK(titles[1] == "While a Point Is On (5)");

    auto heads = out.row("No.");
    REQUIRE(heads.size() == 8);
    CHECK(heads[1] == "Count");
    CHECK(heads[2] == "Actual");
    CHECK(heads[3] == "Exp'd");
}

TEST_CASE("Table dice hard ways")
{
    Ctrl::TableStatsSnapshot snap;
    auto& rs = snap.alltime.rollStats;
    rs.hardwayCounts[6].wins.count_ = 3;
    rs.hardwayEasy[6].count_        = 5;
    rs.hardwaySeven[6].count_       = 22;

    auto out = StatsReports::tableDice(snap, StatsView::AllTime);

    auto six = out.row("6");
    REQUIRE(six.size() >= 6);
    CHECK(six[1] == "3");
    CHECK(six[2] == "5");
    CHECK(six[3] == "22");
    CHECK(six[4] == "10.0%");        // 3 of 30
    CHECK(six[5] == "9.1%");         // 1 of 11 ways

    auto four = out.row("4");
    REQUIRE(four.size() >= 6);
    CHECK(four[1] == F::Dash);
    CHECK(four[4] == F::Dash);
    CHECK(four[5] == "11.1%");       // 1 of 9 ways
}

TEST_CASE("Table dice probabilities")
{
    Ctrl::TableStatsSnapshot snap;
    auto out = StatsReports::tableDice(snap, StatsView::AllTime);

    // How many cells anywhere on the screen have this text
    auto occurrences = [&out](const std::string& text)
    {
        int n = 0;
        for (const auto& line : out.lines())
            for (const auto& cell : line.cells)
                if (cell.text == text) n++;
        return n;
    };

    CHECK(occurrences("6/36") == 1);     // Seven
    CHECK(occurrences("5/36") == 2);     // Six and eight
    CHECK(occurrences("1/36") == 2);     // Two and twelve
    CHECK(occurrences("Sum")  == 1);
}

namespace {

// The text of the cell after the one with this label, anywhere on the screen.
std::string
after(const StatsLines& out, const std::string& label)
{
    for (const auto& line : out.lines())
    {
        for (std::size_t i = 0; i + 1 < line.cells.size(); i++)
        {
            if (line.cells[i].text == label) return line.cells[i + 1].text;
        }
    }
    return {};
}

void
fillStreaks(Craps::RollStats& rs)
{
    for (int i = 0; i < 4; i++)  rs.numberCounts[6].bump();
    rs.numberCounts[6].disarm();
    for (int i = 0; i < 2; i++)  rs.numberCounts[6].bump();    // Now 2
    for (int i = 0; i < 12; i++) rs.droughts[7].bump();
    for (int i = 0; i < 25; i++) rs.shooterCounts.bump();
    for (int i = 0; i < 3; i++)  rs.hardwayCounts[8].wins.bump();
    for (int i = 0; i < 5; i++)  rs.passLineWins.bump();
}

} // namespace

TEST_CASE("Table streaks of the session show the streak in progress")
{
    Ctrl::TableStatsSnapshot snap;
    fillStreaks(snap.session.rollStats);

    auto out = StatsReports::tableStreaks(snap, StatsView::Session);

    auto six = out.row("6");
    REQUIRE(six.size() >= 5);
    CHECK(six[1] == "4");            // Longest run
    CHECK(six[2] == "2");            // Now
    CHECK(six[3] == F::Dash);        // No drought of sixes counted
    CHECK(six[4] == F::Dash);

    auto seven = out.row("7");
    REQUIRE(seven.size() >= 5);
    CHECK(seven[3] == "12");
    CHECK(seven[4] == "12");

    CHECK(after(out, "Most rolls by one shooter") == "25");
    CHECK(after(out, "Hard 8 wins in a row")      == "3");
    CHECK(after(out, "Hard 4 wins in a row")      == F::Dash);
    CHECK(after(out, "Wins in a row")             == "5");     // Pass Line
}

TEST_CASE("Table streaks of all time have no streak in progress")
{
    Ctrl::TableStatsSnapshot snap;
    fillStreaks(snap.alltime.rollStats);

    auto out = StatsReports::tableStreaks(snap, StatsView::AllTime);

    auto six = out.row("6");
    REQUIRE(six.size() >= 3);
    CHECK(six[1] == "4");
    CHECK(six[2] == F::Dash);        // The drought, not Now

    auto seven = out.row("7");
    REQUIRE(seven.size() >= 3);
    CHECK(seven[2] == "12");

    // Column heads: Number, Longest run, Longest drought, no Now
    auto heads = out.row("Number");
    REQUIRE(heads.size() >= 3);
    CHECK(heads[1] == "Longest run");
    CHECK(heads[2] == "Longest drought");
}

TEST_CASE("Table streaks of a table not in play has a note in the session view")
{
    Ctrl::TableStatsSnapshot snap;
    snap.fromFile = true;
    auto out = StatsReports::tableStreaks(snap, StatsView::Session);
    REQUIRE(out.size() > 0);
    CHECK(out.lines()[0].kind == StatsLine::Kind::Note);

    auto heads = out.row("Number");
    REQUIRE(heads.size() >= 3);
    CHECK(heads[2] == "Longest drought");    // No Now column
}

TEST_CASE("Table dice of a table not in play has a note in the session view")
{
    Ctrl::TableStatsSnapshot snap;
    snap.fromFile = true;
    auto out = StatsReports::tableDice(snap, StatsView::Session);
    REQUIRE(out.size() > 0);
    CHECK(out.lines()[0].kind == StatsLine::Kind::Note);
}

//----------------------------------------------------------------

TEST_CASE("notBuilt and unavailable give notes")
{
    auto a = StatsReports::notBuilt("Dice");
    REQUIRE(a.size() == 1);
    CHECK(a.lines()[0].kind == StatsLine::Kind::Note);
    CHECK(a.lines()[0].text.find("Dice") != std::string::npos);

    auto b = StatsReports::unavailable("no such file");
    CHECK(b.size() == 3);
}

//----------------------------------------------------------------
