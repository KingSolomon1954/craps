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

namespace {

Craps::RollRecord
roll(unsigned d1, unsigned d2, bool sevenOut = false, bool passWin = false,
     bool point = false)
{
    Craps::RollRecord r;
    r.d1 = d1;
    r.d2 = d2;
    r.sevenOut = sevenOut;
    r.passLineWinner = passWin;
    r.point = point;
    return r;
}

// The first cell with this text, anywhere on the screen
const StatsCell*
findCell(const StatsLines& out, const std::string& text)
{
    for (const auto& line : out.lines())
        for (const auto& cell : line.cells)
            if (cell.text == text) return &cell;
    return nullptr;
}

bool
anyCellContains(const StatsLines& out, const std::string& part)
{
    for (const auto& line : out.lines())
        for (const auto& cell : line.cells)
            if (cell.text.find(part) != std::string::npos) return true;
    return false;
}

// Newest first: 7 2 7 4 12 7 10 3 7 7
std::deque<Craps::RollRecord>
tenRolls()
{
    return {roll(3, 4, true), roll(1, 1), roll(3, 4), roll(2, 2),
            roll(6, 6),       roll(3, 4), roll(5, 5, false, false, true),
            roll(1, 2),       roll(3, 4), roll(4, 3, false, true)};
}

} // namespace

TEST_CASE("Roll history notes when there is nothing to show")
{
    std::deque<Craps::RollRecord> none;

    auto allTime = StatsReports::rollHistory(tenRolls(), true, StatsView::AllTime);
    REQUIRE(allTime.size() == 1);
    CHECK(allTime.lines()[0].text.find("current session") != std::string::npos);

    auto notInPlay = StatsReports::rollHistory(tenRolls(), false, StatsView::Session);
    REQUIRE(notInPlay.size() == 1);
    CHECK(notInPlay.lines()[0].text.find("table in play") != std::string::npos);

    auto empty = StatsReports::rollHistory(none, true, StatsView::Session);
    REQUIRE(empty.size() == 1);
    CHECK(empty.lines()[0].text.find("No rolls") != std::string::npos);
}

TEST_CASE("Roll history grid cells and their colors")
{
    auto out = StatsReports::rollHistory(tenRolls(), true, StatsView::Session);

    // The newest roll is the first cell, and it was a seven out
    const StatsCell* newest = findCell(out, "7(3,4)");
    REQUIRE(newest != nullptr);
    CHECK(newest->style == StatsStyle::RollSevenOut);

    const StatsCell* point = findCell(out, "10(5,5)");
    REQUIRE(point != nullptr);
    CHECK(point->style == StatsStyle::RollPoint);

    const StatsCell* win = findCell(out, "7(4,3)");
    REQUIRE(win != nullptr);
    CHECK(win->style == StatsStyle::RollPassWin);

    const StatsCell* plain = findCell(out, "2(1,1)");
    REQUIRE(plain != nullptr);
    CHECK(plain->style == StatsStyle::Plain);
}

TEST_CASE("Roll history reads down a column then across")
{
    std::deque<Craps::RollRecord> rolls;
    for (unsigned i = 0; i < 20; i++) rolls.push_back(roll(1 + i % 6, 1));

    auto out = StatsReports::rollHistory(rolls, true, StatsView::Session);

    // Roll 0 is the top of column 0. Roll 15 is the top of column 1.
    const StatsCell* first = findCell(out, "2(1,1)");        // Roll 0
    REQUIRE(first != nullptr);
    CHECK(first->col == 8);

    const StatsLine* gridTop = nullptr;
    for (const auto& line : out.lines())
        if (line.kind == StatsLine::Kind::Cells && line.cells.size() >= 2 &&
            line.cells[0].text == "2(1,1)") { gridTop = &line; break; }
    REQUIRE(gridTop != nullptr);
    CHECK(gridTop->cells[1].col == 18);                       // Next column
    CHECK(gridTop->cells[1].text == "5(4,1)");           // Roll 15
}

TEST_CASE("Roll history distribution, deviation and last seen")
{
    auto out = StatsReports::rollHistory(tenRolls(), true, StatsView::Session);

    auto seven = out.row("7");
    REQUIRE(seven.size() >= 7);
    CHECK(seven[2] == "5");              // Count
    CHECK(seven[3] == "50.0%");          // Actual
    CHECK(seven[4] == "16.7%");          // Expected
    CHECK(seven[5] == "+33.3");          // Deviation
    CHECK(seven[6] == "now");

    auto two = out.row("2");
    REQUIRE(two.size() >= 7);
    CHECK(two[2] == "1");
    CHECK(two[5] == "+7.2");
    CHECK(two[6] == "1 ago");

    auto twelve = out.row("12");
    REQUIRE(twelve.size() >= 7);
    CHECK(twelve[6] == "4 ago");

    auto nine = out.row("9");
    REQUIRE(nine.size() >= 7);
    CHECK(nine[2] == F::Dash);           // Never rolled
    CHECK(nine[6] == F::Dash);
    CHECK(nine[5] == "-11.1");           // 0.0 against 11.1
}

TEST_CASE("Roll history summary counts")
{
    auto out = StatsReports::rollHistory(tenRolls(), true, StatsView::Session);

    CHECK(after(out, "Rolls shown")    == "10");
    CHECK(after(out, "Seven-outs")     == "1");
    CHECK(after(out, "Pass line wins") == "1");
    CHECK(after(out, "Points set")     == "1");
    CHECK(after(out, "Most rolled")    == "7 (5)");
}

TEST_CASE("Roll history says there are too few rolls to judge fairness")
{
    auto out = StatsReports::rollHistory(tenRolls(), true, StatsView::Session);
    CHECK(anyCellContains(out, "Too few rolls to judge"));
}

TEST_CASE("Roll history fair dice and unfair dice")
{
    // Every way two dice can fall once: exactly as expected
    std::deque<Craps::RollRecord> fair;
    for (unsigned a = 1; a <= 6; a++)
        for (unsigned b = 1; b <= 6; b++) fair.push_back(roll(a, b));

    auto fairOut = StatsReports::rollHistory(fair, true, StatsView::Session);
    CHECK(anyCellContains(fairOut, "Chi-square 0.0"));
    CHECK(anyCellContains(fairOut, "normal variation"));

    // Thirty-six sixes
    std::deque<Craps::RollRecord> stuck(36, roll(6, 6));
    auto stuckOut = StatsReports::rollHistory(stuck, true, StatsView::Session);
    CHECK(anyCellContains(stuckOut, "unusual"));
}

TEST_CASE("Roll history fills at most the screen")
{
    std::deque<Craps::RollRecord> many(Craps::RollRecorder::Capacity, roll(3, 4));
    auto out = StatsReports::rollHistory(many, true, StatsView::Session);
    CHECK(out.size() <= 30);
    CHECK(after(out, "Rolls shown") == "120");
}

//----------------------------------------------------------------

namespace {

// Indexes of a repeaters row: number, zero, hits 1 to 9, 10+, runs, avg, best
constexpr std::size_t IxZero = 1, IxOne = 2, IxTwo = 3, IxTen = 11,
                      IxRuns = 12, IxAvg = 13, IxBest = 14;

void
hitRun(Craps::Repeaters& r, unsigned number, unsigned hits)
{
    for (unsigned k = 0; k < hits; k++) r.hit(number);
    r.endRun();
}

} // namespace

TEST_CASE("Table repeaters rows count runs by hits")
{
    Ctrl::TableStatsSnapshot s;
    auto& pr = s.alltime.rollStats.pointRepeaters;
    hitRun(pr, 6, 1);
    hitRun(pr, 6, 1);
    hitRun(pr, 6, 3);
    hitRun(pr, 6, 12);

    auto out = StatsReports::tableRepeaters(s, StatsView::AllTime);
    const auto rows = out.rows("6");
    REQUIRE(rows.size() == 2);           // Point block, then place block
    const auto& r = rows[0];
    REQUIRE(r.size() == 15);
    CHECK(r[IxOne]  == "2");
    CHECK(r[IxTwo]  == F::countOrDash(0));
    CHECK(r[4]      == "1");             // 3 hits
    CHECK(r[IxTen]  == "1");             // 12 hits is 10+
    CHECK(r[IxRuns] == "4");
    CHECK(r[IxAvg]  == F::ratio(17, 4));
    CHECK(r[IxBest] == "12");
    CHECK(r[IxZero] == "");              // Point repeaters have no zeros
}

TEST_CASE("Table repeaters list every number but seven in the point block")
{
    Ctrl::TableStatsSnapshot s;
    auto out = StatsReports::tableRepeaters(s, StatsView::AllTime);
    CHECK(out.rows("7").empty());
    CHECK(out.rows("2").size()  == 1);   // Not a place number
    CHECK(out.rows("12").size() == 1);
    CHECK(out.rows("4").size()  == 2);
}

TEST_CASE("Table repeaters place block shows zero hit runs")
{
    Ctrl::TableStatsSnapshot s;
    auto& pl = s.alltime.rollStats.placeRepeaters;
    pl.endRun(true);                     // Every number lost with no hits
    hitRun(pl, 8, 2);

    auto out = StatsReports::tableRepeaters(s, StatsView::AllTime);
    const auto rows = out.rows("8");
    REQUIRE(rows.size() == 2);
    const auto& r = rows[1];
    CHECK(r[IxZero] == "1");
    CHECK(r[IxTwo]  == "1");
    CHECK(r[IxRuns] == "2");
    CHECK(r[IxAvg]  == F::ratio(2, 2));
    CHECK(r[IxBest] == "2");
}

TEST_CASE("Table repeaters with nothing recorded show dashes")
{
    Ctrl::TableStatsSnapshot s;
    auto out = StatsReports::tableRepeaters(s, StatsView::AllTime);
    const auto r = out.rows("6")[0];
    CHECK(r[IxRuns] == std::string(F::Dash));
    CHECK(r[IxAvg]  == std::string(F::Dash));
    CHECK(r[IxBest] == std::string(F::Dash));
}

TEST_CASE("Table repeaters session and all-time use their own numbers")
{
    Ctrl::TableStatsSnapshot s;
    hitRun(s.session.rollStats.pointRepeaters, 5, 1);
    hitRun(s.alltime.rollStats.pointRepeaters, 5, 2);
    hitRun(s.alltime.rollStats.pointRepeaters, 5, 2);

    CHECK(StatsReports::tableRepeaters(s, StatsView::Session).rows("5")[0][IxRuns] == "1");
    CHECK(StatsReports::tableRepeaters(s, StatsView::AllTime).rows("5")[0][IxRuns] == "2");
}

TEST_CASE("Table repeaters of a table not in play has a note in the session view")
{
    Ctrl::TableStatsSnapshot s;
    s.fromFile = true;
    auto a = StatsReports::tableRepeaters(s, StatsView::Session);
    CHECK(a.lines()[0].kind == StatsLine::Kind::Note);
    auto b = StatsReports::tableRepeaters(s, StatsView::AllTime);
    CHECK(b.lines()[0].kind != StatsLine::Kind::Note);
}

TEST_CASE("Player repeaters have pass line, place and buy blocks")
{
    Ctrl::PlayerStatsSnapshot s;
    hitRun(s.alltime.pointRepeaters, 6, 2);
    hitRun(s.alltime.placeRepeaters, 6, 1);
    hitRun(s.alltime.buyRepeaters,   6, 4);

    auto out = StatsReports::playerRepeaters(s, StatsView::AllTime);
    const auto rows = out.rows("6");
    REQUIRE(rows.size() == 3);
    CHECK(rows[0][IxTwo]  == "1");
    CHECK(rows[1][IxOne]  == "1");
    CHECK(rows[2][5]      == "1");       // 4 hits
    CHECK(rows[2][IxBest] == "4");
    CHECK(out.rows("2").empty());        // Only point numbers
    CHECK(out.size() <= 30);
}

TEST_CASE("Player repeaters of a player not in play has a note in the session view")
{
    Ctrl::PlayerStatsSnapshot s;
    s.fromFile = true;
    CHECK(StatsReports::playerRepeaters(s, StatsView::Session).lines()[0].kind
          == StatsLine::Kind::Note);
}

TEST_CASE("Table repeaters fit the screen")
{
    Ctrl::TableStatsSnapshot s;
    CHECK(StatsReports::tableRepeaters(s, StatsView::AllTime).size() <= 30);
}

//----------------------------------------------------------------

namespace {

// Indexes of a line bets row: label, wins, losses, win %, col 4, col 5
constexpr std::size_t LbRight = 6;   // A right block follows 6 cells
constexpr std::size_t LbWins = 1, LbLoss = 2, LbPct = 3, LbC4 = 4, LbC5 = 5;

void
addOutcome(Craps::BetStats& bs, BetName name, const std::string& suffix,
           unsigned wins, Gen::Money winAmt, unsigned losses, Gen::Money loseAmt,
           Gen::Money winOdds = 0)
{
    auto& o = bs.byBet[EnumBetName::toString(name) + suffix];
    o.wins.count        = wins;
    o.wins.amount       = winAmt;
    o.wins.oddsAmount   = winOdds;
    o.losses.count      = losses;
    o.losses.amount     = loseAmt;
}

} // namespace

TEST_CASE("Table line bets rows count wins, losses and runs by point")
{
    Ctrl::TableStatsSnapshot s;
    auto& rs = s.alltime.rollStats;
    rs.passPntCnts[6].wins.count_      = 6;
    rs.passPntCnts[6].wins.maxRepeats  = 2;     // Longest run is 3
    rs.passPntCnts[6].lose.count_      = 2;
    rs.passWinsComeOut.count_          = 10;
    rs.passLoseComeOut.count_          = 5;

    auto out = StatsReports::tableLineBets(s, StatsView::AllTime);
    const auto six = out.rows("6");
    REQUIRE(six.size() == 2);                   // Pass block, then Come block
    CHECK(six[0][LbWins] == "6");
    CHECK(six[0][LbLoss] == "2");
    CHECK(six[0][LbPct]  == F::percent(6, 8));
    CHECK(six[0][LbC4]   == "3");
    CHECK(six[0][LbC5]   == "1");

    const auto outRows = out.rows("Come out");
    REQUIRE(outRows.size() == 2);               // Pass and Come
    CHECK(outRows[0][LbWins] == "10");
    CHECK(outRows[0][LbLoss] == "5");

    const auto total = out.rows("Total");
    REQUIRE(total.size() == 2);
    CHECK(total[0][LbWins] == "16");            // 6 + 10
    CHECK(total[0][LbLoss] == "7");             // 2 + 5
}

TEST_CASE("Table line bets has a block for each of the four bets")
{
    Ctrl::TableStatsSnapshot s;
    s.alltime.rollStats.dontPassPntCnts[8].wins.count_ = 4;
    s.alltime.rollStats.dontComePntCnts[8].lose.count_ = 3;
    s.alltime.rollStats.comePntCnts[8].wins.count_     = 7;

    auto out = StatsReports::tableLineBets(s, StatsView::AllTime);
    const auto eight = out.rows("8");
    REQUIRE(eight.size() == 2);                 // Top and bottom line
    CHECK(eight[0][LbWins] == F::Dash);         // Pass line, left
    CHECK(eight[0][LbRight + LbWins] == "4");   // Don't Pass, right
    CHECK(eight[1][LbWins] == "7");             // Come, left
    CHECK(eight[1][LbRight + LbLoss] == "3");   // Don't Come, right
}

TEST_CASE("Table line bets with nothing recorded show dashes")
{
    Ctrl::TableStatsSnapshot s;
    auto out = StatsReports::tableLineBets(s, StatsView::AllTime);
    const auto r = out.rows("4")[0];
    CHECK(r[LbWins] == std::string(F::Dash));
    CHECK(r[LbPct]  == std::string(F::Dash));
    CHECK(out.size() <= 30);
}

TEST_CASE("Table line bets session and all-time use their own numbers")
{
    Ctrl::TableStatsSnapshot s;
    s.session.rollStats.passPntCnts[5].wins.count_ = 1;
    s.alltime.rollStats.passPntCnts[5].wins.count_ = 9;
    CHECK(StatsReports::tableLineBets(s, StatsView::Session).rows("5")[0][LbWins] == "1");
    CHECK(StatsReports::tableLineBets(s, StatsView::AllTime).rows("5")[0][LbWins] == "9");
}

TEST_CASE("Table line bets of a table not in play has a note in the session view")
{
    Ctrl::TableStatsSnapshot s;
    s.fromFile = true;
    CHECK(StatsReports::tableLineBets(s, StatsView::Session).lines()[0].kind
          == StatsLine::Kind::Note);
    CHECK(StatsReports::tableLineBets(s, StatsView::AllTime).lines()[0].kind
          != StatsLine::Kind::Note);
}

TEST_CASE("Player line bets show counts, net and odds by point")
{
    Ctrl::PlayerStatsSnapshot s;
    auto& bs = s.alltime.betStats;
    addOutcome(bs, BetName::PassLine, "6", 4, 500, 1, 100, 200);
    addOutcome(bs, BetName::PassLine, "",  2, 20,  3, 30);   // Come out

    auto out = StatsReports::playerLineBets(s, StatsView::AllTime);
    const auto six = out.rows("6");
    REQUIRE(six.size() == 2);
    CHECK(six[0][LbWins] == "4");
    CHECK(six[0][LbLoss] == "1");
    CHECK(six[0][LbPct]  == F::percent(4, 5));
    CHECK(six[0][LbC4]   == F::signedMoney(400));
    CHECK(six[0][LbC5]   == F::signedMoney(200));

    const auto co = out.rows("Come out");
    CHECK(co[0][LbWins] == "2");
    CHECK(co[0][LbC4]   == F::signedMoney(-10));

    const auto total = out.rows("Total");
    REQUIRE(total.size() == 2);                 // Only the left blocks are read
    CHECK(total[0][LbWins] == "6");
    CHECK(total[0][LbLoss] == "4");
    CHECK(total[0][LbC4]   == F::signedMoney(390));
}

TEST_CASE("Player line bets with nothing recorded show dashes")
{
    Ctrl::PlayerStatsSnapshot s;
    auto out = StatsReports::playerLineBets(s, StatsView::AllTime);
    const auto r = out.rows("9")[0];
    CHECK(r[LbWins] == std::string(F::Dash));
    CHECK(r[LbC4]   == std::string(F::Dash));
    CHECK(r[LbC5]   == std::string(F::Dash));
    CHECK(out.size() <= 30);
}

TEST_CASE("Player line bets of a player not in play has a note in the session view")
{
    Ctrl::PlayerStatsSnapshot s;
    s.fromFile = true;
    CHECK(StatsReports::playerLineBets(s, StatsView::Session).lines()[0].kind
          == StatsLine::Kind::Note);
}

//----------------------------------------------------------------

namespace {

// Props and hardways rows: label, wins, losses, win %, c4, c5, c6, c7
constexpr std::size_t PhWins = 1, PhLoss = 2, PhPct = 3, PhC4 = 4, PhC5 = 5,
                      PhC6 = 6, PhC7 = 7;

void
addLoss(Craps::BetStats& bs, const std::string& key, unsigned count)
{
    bs.byBet[key].losses.count = count;
}

} // namespace

TEST_CASE("Table hardways show wins, losses and the way each was lost")
{
    Ctrl::TableStatsSnapshot s;
    auto& rs = s.alltime.rollStats;
    rs.hardwayCounts[6].wins.count_     = 5;
    rs.hardwayCounts[6].wins.maxRepeats = 1;    // Longest run is 2
    rs.hardwayCounts[6].lose.count_     = 7;
    rs.hardwayEasy[6].count_            = 4;
    rs.hardwaySeven[6].count_           = 3;
    rs.hardwayCounts[8].wins.count_     = 1;

    auto out = StatsReports::tablePropsHard(s, StatsView::AllTime);
    const auto six = out.row("6");
    REQUIRE(six.size() >= 7);
    CHECK(six[PhWins] == "5");
    CHECK(six[PhLoss] == "7");
    CHECK(six[PhPct]  == F::percent(5, 12));
    CHECK(six[PhC4]   == "2");
    CHECK(six[PhC5]   == "4");
    CHECK(six[PhC6]   == "3");

    const auto total = out.row("Total");
    REQUIRE(total.size() >= 7);
    CHECK(total[PhWins] == "6");
    CHECK(total[PhLoss] == "7");
}

TEST_CASE("Table one roll bets are counted from the numbers rolled")
{
    Ctrl::TableStatsSnapshot s;
    auto& rs = s.alltime.rollStats;
    rs.numberCounts[7].count_  = 10;
    rs.numberCounts[6].count_  = 30;
    rs.numberCounts[2].count_  = 1;
    rs.numberCounts[12].count_ = 2;
    rs.fieldBetWins.count_     = 9;
    rs.fieldBetLose.count_     = 11;
    rs.fieldBetWins.maxRepeats = 3;             // Longest run is 4

    auto out = StatsReports::tablePropsHard(s, StatsView::AllTime);

    const auto seven = out.row("Any Seven");
    CHECK(seven[PhWins] == "10");
    CHECK(seven[PhLoss] == "33");
    CHECK(seven.back()  == "7");

    const auto craps = out.row("Any Craps");
    CHECK(craps[PhWins] == "3");
    CHECK(craps.back()  == "2, 3, 12");

    const auto horn = out.row("Horn");
    CHECK(horn[PhWins] == "3");
    CHECK(horn.back()  == "2, 3, 11, 12");

    const auto field = out.row("Field");
    CHECK(field[PhWins] == "9");
    CHECK(field[PhLoss] == "11");
    CHECK(field[PhC4]   == "4");
    CHECK(field[PhC5]   == "1");              // Losses, but never twice in a row
    CHECK(field.back()  == "2, 3, 4, 9, 10, 11, 12");
}

TEST_CASE("Table props and hardways with nothing recorded show dashes")
{
    Ctrl::TableStatsSnapshot s;
    auto out = StatsReports::tablePropsHard(s, StatsView::AllTime);
    CHECK(out.row("4")[PhWins] == std::string(F::Dash));
    CHECK(out.row("4")[PhPct]  == std::string(F::Dash));
    CHECK(out.row("World")[PhWins] == std::string(F::Dash));
    CHECK(out.size() <= 30);
}

TEST_CASE("Table props and hardways sessions and notes")
{
    Ctrl::TableStatsSnapshot s;
    s.session.rollStats.hardwayCounts[4].wins.count_ = 1;
    s.alltime.rollStats.hardwayCounts[4].wins.count_ = 8;
    CHECK(StatsReports::tablePropsHard(s, StatsView::Session).row("4")[PhWins] == "1");
    CHECK(StatsReports::tablePropsHard(s, StatsView::AllTime).row("4")[PhWins] == "8");

    s.fromFile = true;
    CHECK(StatsReports::tablePropsHard(s, StatsView::Session).lines()[0].kind
          == StatsLine::Kind::Note);
}

TEST_CASE("Player hardways show money and the way each was lost")
{
    Ctrl::PlayerStatsSnapshot s;
    auto& bs = s.alltime.betStats;
    addOutcome(bs, BetName::Hardway, "8", 2, 70, 3, 15);
    bs.byBet["Hardway8"].wins.amountBet   = 10;
    bs.byBet["Hardway8"].losses.amountBet = 15;
    addLoss(bs, "Hardway8@8", 1);
    addLoss(bs, "Hardway8@7", 2);

    auto out = StatsReports::playerPropsHard(s, StatsView::AllTime);
    const auto eight = out.row("8");
    REQUIRE(eight.size() >= 8);
    CHECK(eight[PhWins] == "2");
    CHECK(eight[PhLoss] == "3");
    CHECK(eight[PhC4]   == F::moneyOrDash(25));
    CHECK(eight[PhC5]   == F::signedMoney(55));
    CHECK(eight[PhC6]   == "1");
    CHECK(eight[PhC7]   == "2");
    CHECK(out.row("Total")[PhWins] == "2");
}

TEST_CASE("Player one roll bets show wins, losses and net")
{
    Ctrl::PlayerStatsSnapshot s;
    auto& bs = s.alltime.betStats;
    addOutcome(bs, BetName::AnySeven, "", 1, 40, 4, 20);
    addOutcome(bs, BetName::Field, "5", 0, 0, 2, 10);     // Field is per number
    addOutcome(bs, BetName::Field, "12", 1, 20, 0, 0);

    auto out = StatsReports::playerPropsHard(s, StatsView::AllTime);
    const auto seven = out.row("Any Seven");
    CHECK(seven[PhWins] == "1");
    CHECK(seven[PhLoss] == "4");
    CHECK(seven[PhC5]   == F::signedMoney(20));
    CHECK(seven.back()  == "7");

    const auto field = out.row("Field");
    CHECK(field[PhWins] == "1");
    CHECK(field[PhLoss] == "2");
    CHECK(field[PhC5]   == F::signedMoney(10));
}

TEST_CASE("Player props and hardways with nothing recorded show dashes")
{
    Ctrl::PlayerStatsSnapshot s;
    auto out = StatsReports::playerPropsHard(s, StatsView::AllTime);
    CHECK(out.row("6")[PhWins] == std::string(F::Dash));
    CHECK(out.row("Horn")[PhC5] == std::string(F::Dash));
    CHECK(out.size() <= 30);

    s.fromFile = true;
    CHECK(StatsReports::playerPropsHard(s, StatsView::Session).lines()[0].kind
          == StatsLine::Kind::Note);
}

//----------------------------------------------------------------

namespace {

// Bets ledger rows: label, bets, won, lost, win %, wagered, net, odds net,
// avg rolls, avg rolls of winners, avg rolls of losers
constexpr std::size_t BlBets = 1, BlWon = 2, BlLost = 3, BlPct = 4,
                      BlWager = 5, BlNet = 6, BlOdds = 7, BlRolls = 8,
                      BlWinRolls = 9, BlLoseRolls = 10;

void
fillBets(Craps::BetStats& bs)
{
    auto& pass = bs.byBet["PassLine6"];
    pass.wins.count = 3;   pass.wins.amount = 30;   pass.wins.amountBet = 30;
    pass.wins.oddsAmount = 12;  pass.wins.totDistance = 9;
    pass.losses.count = 1; pass.losses.amount = 10; pass.losses.amountBet = 10;
    pass.losses.totDistance = 3;

    auto& horn = bs.byBet["Horn"];
    horn.losses.count = 2; horn.losses.amount = 10; horn.losses.amountBet = 10;
    horn.losses.totDistance = 2;

    bs.totNumBetsAllBets = 6;  bs.totNumWinsAllBets = 3;  bs.totNumLoseAllBets = 3;
    bs.totAmtAllBets     = 50; bs.totAmtWinsAllBets = 30; bs.totAmtLoseAllBets = 20;
    bs.maxAmtBetOneBet = 25;   bs.maxAmtWinOneBet = 18;   bs.maxAmtLoseOneBet = 10;
    bs.maxAmtKeepOneBet = 40;
    bs.numBetsOneRoll.max = 7;     bs.amtBetsOneRoll.max = 120;
    bs.numBetsWinOneRoll.max = 2;  bs.amtBetsWinOneRoll.max = 50;
    bs.numBetsLoseOneRoll.max = 3; bs.amtBetsLoseOneRoll.max = 60;
    bs.numBetsKeepOneRoll.max = 5; bs.amtBetsKeepOneRoll.max = 90;
}

} // namespace

TEST_CASE("Table bets ledger has a row for every kind of bet")
{
    Ctrl::TableStatsSnapshot s;
    fillBets(s.alltime.betStats);
    auto out = StatsReports::tableBets(s, StatsView::AllTime);

    for (const char* label : {"Pass Line", "Come", "Don't Pass", "Don't Come",
                              "Place", "Buy", "Lay", "Hardway", "Field",
                              "Any Craps", "Any Seven", "Any 7 or 11",
                              "C & E", "Horn", "World", "Progressive", "All Bets"})
        CHECK_MESSAGE(out.row(label).size() == 11, label);
    CHECK(out.size() <= 30);
}

TEST_CASE("Table bets ledger numbers")
{
    Ctrl::TableStatsSnapshot s;
    fillBets(s.alltime.betStats);
    auto out = StatsReports::tableBets(s, StatsView::AllTime);

    const auto pass = out.row("Pass Line");
    CHECK(pass[BlBets]  == "4");
    CHECK(pass[BlWon]   == "3");
    CHECK(pass[BlLost]  == "1");
    CHECK(pass[BlPct]   == F::percent(3, 4));
    CHECK(pass[BlWager] == F::moneyOrDash(40));
    CHECK(pass[BlNet]   == F::signedMoney(20));
    CHECK(pass[BlOdds]  == F::signedMoney(12));
    CHECK(pass[BlRolls] == F::ratio(12, 4));
    CHECK(pass[BlWinRolls]  == F::ratio(9, 3));
    CHECK(pass[BlLoseRolls] == F::ratio(3, 1));

    const auto horn = out.row("Horn");
    CHECK(horn[BlNet]   == F::signedMoney(-10));
    CHECK(horn[BlRolls] == F::ratio(2, 2));
    CHECK(horn[BlWinRolls]  == std::string(F::Dash));   // Never won
    CHECK(horn[BlLoseRolls] == F::ratio(2, 2));

    const auto all = out.row("All Bets");
    CHECK(all[BlBets]  == "6");
    CHECK(all[BlWon]   == "3");
    CHECK(all[BlLost]  == "3");
    CHECK(all[BlWager] == F::moneyOrDash(50));
    CHECK(all[BlNet]   == F::signedMoney(10));
    CHECK(all[BlOdds]  == F::signedMoney(12));
    CHECK(all[BlRolls]     == F::ratio(14, 6));
    CHECK(all[BlWinRolls]  == F::ratio(9, 3));
    CHECK(all[BlLoseRolls] == F::ratio(5, 3));
}

TEST_CASE("Bets ledger shows dashes for a bet never decided")
{
    Ctrl::TableStatsSnapshot s;
    auto out = StatsReports::tableBets(s, StatsView::AllTime);
    const auto lay = out.row("Lay");
    for (std::size_t i = 1; i < lay.size(); i++)
        CHECK_MESSAGE(lay[i] == std::string(F::Dash), i);
}

TEST_CASE("Progressive page has a row for every kind and a grid by number")
{
    Ctrl::PlayerStatsSnapshot s;
    auto& bs = s.alltime.betStats;
    bs.recordProgressive(true,  "PassLineRun", 10, 47);
    bs.recordProgressive(false, "PassLineRun", 10, 10);
    bs.recordProgressive(true,  "PlaceRun6",    5, 12);
    bs.recordProgressive(false, "PlaceRun8",    5,  5);
    bs.recordProgressive(false, "HardwayRun8",  5,  5);

    auto out = StatsReports::playerProgressive(s, StatsView::AllTime);

    const auto pl = out.row("PassLine Run");
    REQUIRE(pl.size() == 7);
    CHECK(pl[1] == "2");                         // Bets
    CHECK(pl[2] == "1");                         // Won
    CHECK(pl[3] == "1");                         // Lost
    CHECK(pl[6] == F::signedMoney(37));          // Net

    const auto all = out.row("All Progressive");
    CHECK(all[1] == "5");
    CHECK(all[6] == F::signedMoney(47 - 10 + 12 - 5 - 5));

    // Place Run adds up its numbers
    const auto place = out.row("Place Run");
    CHECK(place[1] == "2");
    CHECK(place[6] == F::signedMoney(7));

    // The grid: 6 is 1-0 for Place Run, and 8 is 0-1 for both Place and Hardway
    const auto six = out.row("6");
    REQUIRE(six.size() == 9);
    CHECK(six[1] == "1-0");
    CHECK(six[2] == F::signedMoney(12));
    const auto eight = out.row("8");
    CHECK(eight[1] == "0-1");
    CHECK(eight[5] == "0-1");                    // Hardway Run
    // Nobody can have a Hardway Run on the 5
    const auto five = out.row("5");
    CHECK(five[5] == std::string(F::Dash));
    CHECK(out.size() <= 30);
}

TEST_CASE("Progressive page is the same for a table")
{
    Ctrl::TableStatsSnapshot s;
    s.alltime.betStats.recordProgressive(true, "FieldRun", 5, 9);
    auto out = StatsReports::tableProgressive(s, StatsView::AllTime);
    CHECK(out.row("Field Run")[1] == "1");
    CHECK(out.row("All Progressive")[6] == F::signedMoney(9));
}

TEST_CASE("Bets ledger counts progressive bets in its own row")
{
    Ctrl::PlayerStatsSnapshot s;
    fillBets(s.alltime.betStats);
    const auto before = StatsReports::playerBets(s, StatsView::AllTime)
                            .row("All Bets");
    s.alltime.betStats.recordProgressive(true, "FieldRun", 5, 9);
    auto out = StatsReports::playerBets(s, StatsView::AllTime);

    const auto prog = out.row("Progressive");
    CHECK(prog[BlBets] == "1");
    CHECK(prog[BlNet]  == F::signedMoney(9));
    CHECK(prog[BlRolls] == std::string(F::Dash));

    // All Bets includes it, and its average rolls are for the other bets
    const auto all = out.row("All Bets");
    CHECK(all[BlBets]  == "7");
    CHECK(all[BlRolls] == before[BlRolls]);
    CHECK(out.size() <= 30);
}

TEST_CASE("Bets ledger biggest and most in one roll")
{
    Ctrl::PlayerStatsSnapshot s;
    fillBets(s.alltime.betStats);
    auto out = StatsReports::playerBets(s, StatsView::AllTime);

    CHECK(out.valueOf("Bet")  == F::moneyOrDash(25));
    CHECK(out.valueOf("Win")  == F::moneyOrDash(18));
    CHECK(out.valueOf("Loss") == F::moneyOrDash(10));
    CHECK(out.valueOf("Bet that stayed up")   == F::moneyOrDash(40));
    CHECK(out.valueOf("Bets on the table")    == "7");
    CHECK(out.valueOf("Money on the table")   == F::moneyOrDash(120));
    CHECK(out.valueOf("Bets won")             == "2");
    CHECK(out.valueOf("Money won")            == F::moneyOrDash(50));
    CHECK(out.valueOf("Bets lost")            == "3");
    CHECK(out.valueOf("Money lost")           == F::moneyOrDash(60));
    CHECK(out.valueOf("Bets that stayed up")  == "5");
    CHECK(out.valueOf("Money that stayed up") == F::moneyOrDash(90));
}

TEST_CASE("Bets ledger session and all-time use their own numbers and notes")
{
    Ctrl::PlayerStatsSnapshot s;
    s.alltime.betStats.maxAmtBetOneBet = 25;
    s.session.betStats.maxAmtBetOneBet = 5;
    CHECK(StatsReports::playerBets(s, StatsView::Session).valueOf("Bet") == F::moneyOrDash(5));
    CHECK(StatsReports::playerBets(s, StatsView::AllTime).valueOf("Bet") == F::moneyOrDash(25));

    s.fromFile = true;
    CHECK(StatsReports::playerBets(s, StatsView::Session).lines()[0].kind
          == StatsLine::Kind::Note);
    CHECK(StatsReports::playerBets(s, StatsView::AllTime).lines()[0].kind
          != StatsLine::Kind::Note);

    Ctrl::TableStatsSnapshot t;
    t.fromFile = true;
    CHECK(StatsReports::tableBets(t, StatsView::Session).lines()[0].kind
          == StatsLine::Kind::Note);
}

//----------------------------------------------------------------

namespace {

// Session rows: date, duration, bets, intake, payout, balance, result %,
// players
constexpr std::size_t SsBets = 2, SsIntake = 3, SsPayout = 4, SsBalance = 5,
                      SsResult = 6, SsPlayers = 7;

void
addSessions(Craps::SessionHistory& h, unsigned count)
{
    for (unsigned k = 1; k <= count; k++)
        h.addSessionSummary(k, 10 * k, 100 * k, 150 * k);   // Bets 10k, in 100k
}

// The rows of the session list: the Cells rows of eight cells that are not
// the column heads.
std::vector<std::vector<std::string>>
sessionRows(const StatsLines& out)
{
    std::vector<std::vector<std::string>> rows;
    for (const auto& l : out.lines())
    {
        if (l.kind != StatsLine::Kind::Cells || l.cells.size() != 8)
            continue;
        if (l.cells[0].text == "Date")
            continue;
        std::vector<std::string> r;
        for (const auto& c : l.cells) r.push_back(c.text);
        rows.push_back(std::move(r));
    }
    return rows;
}

} // namespace

TEST_CASE("Table bank all-time numbers")
{
    Ctrl::TableStatsSnapshot s;
    auto& b = s.bankAlltime;
    b.numDeposits = 4;  b.amtDeposited = 4000;
    b.numWithdrawals = 3; b.amtWithdrawn = 5200;
    b.numRefills = 1;   b.amtRefilled = 500;
    b.maxAmtDepositedSession = 2500;
    b.maxAmtWithdrawnSession = 0;

    auto out = StatsReports::tableBank(s, StatsView::AllTime);
    CHECK(out.valueOf("Deposits")          == "4");
    CHECK(out.valueOf("Amount deposited")  == F::moneyOrDash(4000));
    CHECK(out.valueOf("Withdrawals")       == "3");
    CHECK(out.valueOf("Amount withdrawn")  == F::moneyOrDash(5200));
    CHECK(out.valueOf("Refills")           == "1");
    CHECK(out.valueOf("Amount refilled")   == F::moneyOrDash(500));
    CHECK(out.valueOf("Most deposited in a session") == F::moneyOrDash(2500));
    CHECK(out.valueOf("Most withdrawn in a session") == std::string(F::Dash));
    CHECK(out.size() <= 30);
}

TEST_CASE("Bank session view shows only the session's bank and no list")
{
    Ctrl::PlayerStatsSnapshot s;
    s.bankSession.numDeposits  = 2;
    s.bankSession.amtDeposited = 300;
    s.bankAlltime.numDeposits  = 9;
    addSessions(s.alltime.sessionHistory, 3);

    auto out = StatsReports::playerBank(s, StatsView::Session);
    CHECK(out.valueOf("Deposits") == "2");
    CHECK(out.valueOf("Most deposited in a session").empty());
    CHECK(sessionRows(out).empty());

    CHECK(StatsReports::playerBank(s, StatsView::AllTime).valueOf("Deposits") == "9");
}

TEST_CASE("Session list is newest first with the balance the subject kept")
{
    Ctrl::PlayerStatsSnapshot p;
    addSessions(p.alltime.sessionHistory, 3);
    auto rows = sessionRows(StatsReports::playerBank(p, StatsView::AllTime));
    REQUIRE(rows.size() == 3);
    CHECK(rows[0][SsBets]    == "30");              // The third is newest
    CHECK(rows[0][SsIntake]  == F::moneyOrDash(300));
    CHECK(rows[0][SsPayout]  == F::moneyOrDash(450));
    CHECK(rows[0][SsBalance] == F::signedMoney(-150));   // Intake less payout
    CHECK(rows[0][SsResult]  == F::signedPercent(-150, 450));  // Of the payout
    CHECK(rows[0][SsPlayers] == "3");
    CHECK(rows[2][SsBets]    == "10");

    Ctrl::TableStatsSnapshot t;
    addSessions(t.alltime.sessionHistory, 2);
    auto trows = sessionRows(StatsReports::tableBank(t, StatsView::AllTime));
    REQUIRE(trows.size() == 2);
    CHECK(trows[0][SsBalance] == F::signedMoney(-100));  // Intake less payout
    CHECK(trows[0][SsResult]  == F::signedPercent(-100, 200));   // Of the intake
}

TEST_CASE("Session list scrolls and clamps")
{
    Ctrl::PlayerStatsSnapshot s;
    addSessions(s.alltime.sessionHistory, 20);

    auto top = StatsReports::playerBank(s, StatsView::AllTime, 0);
    auto rows = sessionRows(top);
    const int shown = static_cast<int>(rows.size());
    REQUIRE(shown >= 3);
    REQUIRE(shown < 20);
    CHECK(rows[0][SsBets] == "200");
    CHECK(top.scrollPos() == 0);
    CHECK(top.scrollMax() == 20 - shown);
    CHECK(static_cast<int>(top.size()) <= StatsLayout::MaxLines);

    auto mid = StatsReports::playerBank(s, StatsView::AllTime, 3);
    CHECK(sessionRows(mid)[0][SsBets] == "170");
    CHECK(mid.scrollPos() == 3);
    CHECK(static_cast<int>(mid.size()) <= StatsLayout::MaxLines);

    auto past = StatsReports::playerBank(s, StatsView::AllTime, 99);
    CHECK(past.scrollPos() == 20 - shown);
    auto prows = sessionRows(past);
    CHECK(static_cast<int>(prows.size()) == shown);
    CHECK(prows.back()[SsBets] == "10");           // The oldest

    auto before = StatsReports::playerBank(s, StatsView::AllTime, -5);
    CHECK(before.scrollPos() == 0);
}

TEST_CASE("Session list that fits has nothing to scroll")
{
    Ctrl::TableStatsSnapshot s;
    addSessions(s.alltime.sessionHistory, 5);
    auto out = StatsReports::tableBank(s, StatsView::AllTime, 4);
    CHECK(out.scrollMax() == 0);
    CHECK(out.scrollPos() == 0);
    CHECK(sessionRows(out).size() == 5);
}

TEST_CASE("Bank with no sessions says so")
{
    Ctrl::TableStatsSnapshot s;
    auto out = StatsReports::tableBank(s, StatsView::AllTime);
    CHECK(sessionRows(out).empty());
    CHECK(out.row("No sessions have been saved yet.").size() == 1);
}

TEST_CASE("Bank of a subject not in play has a note in the session view")
{
    Ctrl::TableStatsSnapshot t;
    t.fromFile = true;
    CHECK(StatsReports::tableBank(t, StatsView::Session).lines()[0].kind
          == StatsLine::Kind::Note);
    CHECK(StatsReports::tableBank(t, StatsView::AllTime).lines()[0].kind
          != StatsLine::Kind::Note);

    Ctrl::PlayerStatsSnapshot p;
    p.fromFile = true;
    CHECK(StatsReports::playerBank(p, StatsView::Session).lines()[0].kind
          == StatsLine::Kind::Note);
}

TEST_CASE("Bank shows the starting bank, the bank at session start and now")
{
    Ctrl::PlayerStatsSnapshot s;
    s.originalStartBalance = 30000;
    s.sessionStartBalance  = 32000;
    s.balance              = 31000;

    auto all = StatsReports::playerBank(s, StatsView::AllTime);
    CHECK(all.valueOf("Starting bank")          == F::money(30000));
    CHECK(all.valueOf("Bank at session start")  == F::money(32000));
    CHECK(all.valueOf("Bank now")               == F::money(31000));
    CHECK(all.valueOf("Change since install")   == F::signedMoney(1000));

    auto ses = StatsReports::playerBank(s, StatsView::Session);
    CHECK(ses.valueOf("Change this session")    == F::signedMoney(-1000));

    s.originalStartBalance = 0;                 // Saved before it was kept
    CHECK(StatsReports::playerBank(s, StatsView::AllTime).valueOf("Starting bank")
          == std::string(F::Dash));
    CHECK(StatsReports::playerBank(s, StatsView::AllTime).valueOf("Change since install")
          == std::string(F::Dash));
}

TEST_CASE("Bank best and worst session are the ones that kept the most and least")
{
    // Intake less payout: -300, +50, -30
    Ctrl::PlayerStatsSnapshot p;
    p.alltime.sessionHistory.addSessionSummary(1, 10, 100, 400);
    p.alltime.sessionHistory.addSessionSummary(1, 10, 200, 150);
    p.alltime.sessionHistory.addSessionSummary(1, 10, 100, 130);
    auto po = StatsReports::playerBank(p, StatsView::AllTime);
    CHECK(po.valueOf("Best session").find(F::signedMoney(50))     == 0);
    CHECK(po.valueOf("Worst session").find(F::signedMoney(-300))  == 0);

    // A table's bank works the same way.
    Ctrl::TableStatsSnapshot t;
    t.alltime.sessionHistory.addSessionSummary(1, 10, 100, 400);
    t.alltime.sessionHistory.addSessionSummary(1, 10, 200, 150);
    auto to = StatsReports::tableBank(t, StatsView::AllTime);
    CHECK(to.valueOf("Best session").find(F::signedMoney(50))     == 0);
    CHECK(to.valueOf("Worst session").find(F::signedMoney(-300))  == 0);

    Ctrl::PlayerStatsSnapshot none;
    CHECK(StatsReports::playerBank(none, StatsView::AllTime).valueOf("Best session")
          == std::string(F::Dash));
}

TEST_CASE("Bank averages per session")
{
    Ctrl::PlayerStatsSnapshot s;
    // Four sessions have ended.
    for (unsigned k = 0; k < 4; k++)
        s.alltime.sessionHistory.beginNextSession();
    auto& bs = s.alltime.betStats;
    bs.totNumBetsAllBets = 100;  bs.totNumWinsAllBets = 45;  bs.totNumLoseAllBets = 55;
    bs.totAmtAllBets     = 2000;
    s.bankAlltime.amtDeposited = 1000;
    s.bankAlltime.amtWithdrawn = 1400;

    auto out = StatsReports::playerBank(s, StatsView::AllTime);
    REQUIRE(s.alltime.sessionHistory.getNumSessionsAlltime() == 4);
    CHECK(out.valueOf("Avg bets per session")       == F::ratio(100, 4));
    CHECK(out.valueOf("Avg wagered per session")    == F::average(2000, 4));
    CHECK(out.valueOf("Avg bets won per session")   == F::ratio(45, 4));
    CHECK(out.valueOf("Avg bets lost per session")  == F::ratio(55, 4));
    CHECK(out.valueOf("Avg intake per session")     == F::average(1000, 4));
    CHECK(out.valueOf("Avg payout per session")     == F::average(1400, 4));
    CHECK(out.valueOf("Avg balance per session")    == F::signedMoney(-100));
    CHECK(out.valueOf("Result % all sessions")      == F::signedPercent(-400, 1400));
}

TEST_CASE("Bank averages are dashes before any session has ended")
{
    Ctrl::TableStatsSnapshot s;
    auto out = StatsReports::tableBank(s, StatsView::AllTime);
    CHECK(out.valueOf("Avg bets per session")    == std::string(F::Dash));
    CHECK(out.valueOf("Avg balance per session") == std::string(F::Dash));
    CHECK(out.valueOf("Result % all sessions")   == std::string(F::Dash));
}

TEST_CASE("Bank session view shows what was kept and the result percent")
{
    Ctrl::PlayerStatsSnapshot p;
    p.bankSession.amtDeposited = 500;
    p.bankSession.amtWithdrawn = 650;
    auto po = StatsReports::playerBank(p, StatsView::Session);
    CHECK(po.valueOf("Player kept") == F::signedMoney(-150));    // Intake less payout
    CHECK(po.valueOf("Result %")    == F::signedPercent(-150, 650));   // Of the payout

    Ctrl::TableStatsSnapshot t;
    t.bankSession.amtDeposited = 500;
    t.bankSession.amtWithdrawn = 650;
    auto to = StatsReports::tableBank(t, StatsView::Session);
    CHECK(to.valueOf("Table kept") == F::signedMoney(-150));
    CHECK(to.valueOf("Result %")   == F::signedPercent(-150, 500));    // Of the intake
}

TEST_CASE("Bank report never has more lines than the screen holds")
{
    Ctrl::TableStatsSnapshot t;
    addSessions(t.alltime.sessionHistory, 50);
    for (int scroll : {0, 10, 99})
        CHECK(static_cast<int>(StatsReports::tableBank(t, StatsView::AllTime, scroll).size())
              <= StatsLayout::MaxLines);
    CHECK(static_cast<int>(StatsReports::tableBank(Ctrl::TableStatsSnapshot{}, StatsView::AllTime).size())
          <= StatsLayout::MaxLines);
}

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
