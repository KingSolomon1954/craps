//----------------------------------------------------------------
//
// File: StatsReports.cpp
//
//----------------------------------------------------------------

#include <cui/core/StatsReports.h>
#include <cui/core/StatsFormat.h>
#include <craps/BetStats.h>
#include <craps/RollStats.h>
#include <cstdio>
#include <algorithm>
#include <array>

using namespace Cui;
namespace F = Cui::StatsFormat;

namespace {

const char* const NotInPlay =
    "Not part of this session. Press Tab for All-Time statistics.";

// Points that can be established
constexpr unsigned PointNumbers[] = {4, 5, 6, 8, 9, 10};

unsigned long long
pointsMade(const Craps::RollStats& rs)
{
    unsigned long long made = 0;
    for (unsigned p : PointNumbers) made += rs.passPntCnts[p].wins.count();
    return made;
}

long long
diff(Gen::Money a, Gen::Money b)
{
    return static_cast<long long>(a) - static_cast<long long>(b);
}

StatsStyle
resultStyle(long long amount)
{
    if (amount > 0) return StatsStyle::Win;
    if (amount < 0) return StatsStyle::Lose;
    return StatsStyle::Plain;
}

using Row = std::vector<StatsCell>;

// Put two columns of rows side by side, line by line.
void
zipRows(StatsLines& out, std::vector<Row> left, std::vector<Row> right)
{
    const std::size_t lines = std::max(left.size(), right.size());
    left.resize(lines);
    right.resize(lines);
    for (std::size_t k = 0; k < lines; k++)
    {
        Row row = std::move(left[k]);
        for (auto& c : right[k]) row.push_back(std::move(c));
        if (row.empty()) out.blank();
        else             out.cells(std::move(row));
    }
}

// Sessions played and the longest, for the all-time view.
void
sessionsSection(StatsLines& out, const Craps::SessionHistory& h)
{
    out.blank().heading("Sessions");
    out.pairs("Sessions played", F::countOrDash(h.getNumSessionsAlltime()),
              "Longest session",
              h.getNumSessionsAlltime() == 0
                  ? std::string(F::Dash)
                  : F::duration(h.getLongestSessionAlltime()));
    out.pair("First session",
             h.getNumSessionsAlltime() == 0
                 ? std::string(F::Dash)
                 : h.getFirstSessionDate().toString());
}

} // namespace

//----------------------------------------------------------------

StatsLines
StatsReports::tableOverview(const Ctrl::TableStatsSnapshot& snap,
                            StatsView view)
{
    const bool session = (view == StatsView::Session);
    const Craps::TableStats& ts = session ? snap.session : snap.alltime;
    const Craps::RollStats&  rs = ts.rollStats;
    const Craps::BetStats&   bs = ts.betStats;

    StatsLines out;
    if (session && snap.fromFile)
    {
        out.note(NotInPlay).blank();
    }

    const unsigned long long hands = rs.sevenOuts.count();
    const unsigned long long made  = pointsMade(rs);
    const unsigned long long comeOut = rs.comeOutRolls.count();

    out.heading("Dice");
    out.pairs("Rolls",              F::countOrDash(rs.numRolls),
              "Come out rolls",     F::countOrDash(comeOut));
    out.pairs("Hands (seven-outs)", F::countOrDash(hands),
              "Point rolls",        F::countOrDash(rs.pointRolls.count()));
    out.pairs("Rolls per hand",     F::ratio(rs.numRolls, hands),
              "Points established", F::countOrDash(rs.numPointsEstablished));
    out.pairs("Points made",        F::countOrDash(made),
              "Share of points made",
              F::percent(made, rs.numPointsEstablished));
    out.pairs("Points made per hand", F::ratio(made, hands),
              "Bets decided per roll",
              F::ratio(bs.totNumBetsAllBets, rs.numRolls));

    const unsigned long long naturals =
        rs.sevensOnComeOutRoll.count() + rs.elevensOnComeOutRoll.count();
    const unsigned long long craps =
        rs.twosOnComeOutRoll.count() + rs.threesOnComeOutRoll.count() +
        rs.twelvesOnComeOutRoll.count();

    out.blank().heading("Come Out Rolls");
    out.pairs("Naturals (7, 11)",  F::countOrDash(naturals),
              "Share of come out rolls", F::percent(naturals, comeOut));
    out.pairs("Craps (2, 3, 12)",  F::countOrDash(craps),
              "Share of come out rolls", F::percent(craps, comeOut));
    out.pairs("Points established", F::countOrDash(rs.numPointsEstablished),
              "Share of come out rolls",
              F::percent(rs.numPointsEstablished, comeOut));
    out.pairs("Sevens",  F::countOrDash(rs.sevensOnComeOutRoll.count()),
              "Elevens", F::countOrDash(rs.elevensOnComeOutRoll.count()));
    out.pairs("Twos",    F::countOrDash(rs.twosOnComeOutRoll.count()),
              "Threes",  F::countOrDash(rs.threesOnComeOutRoll.count()));
    out.pair ("Twelves", F::countOrDash(rs.twelvesOnComeOutRoll.count()));

    const long long tableNet = diff(bs.totAmtLoseAllBets, bs.totAmtWinsAllBets);

    out.blank().heading("Money");
    out.pairs("Bets decided",       F::countOrDash(bs.totNumBetsAllBets),
              "Amount wagered",     F::moneyOrDash(bs.totAmtAllBets));
    out.pairs("Won by players",     F::moneyOrDash(bs.totAmtWinsAllBets),
              "Lost by players",    F::moneyOrDash(bs.totAmtLoseAllBets),
              StatsStyle::Lose, StatsStyle::Win);
    out.pair ("Table result",
              bs.totNumBetsAllBets == 0 ? std::string(F::Dash)
                                        : F::signedMoney(tableNet),
              resultStyle(tableNet));
    out.pairs("Table hold (of wagered)",
              F::signedPercent(tableNet, bs.totAmtAllBets),
              "Average bet",
              F::average(bs.totAmtAllBets, bs.totNumBetsAllBets));
    out.pairs("Average win",
              F::average(bs.totAmtWinsAllBets, bs.totNumWinsAllBets),
              "Average loss",
              F::average(bs.totAmtLoseAllBets, bs.totNumLoseAllBets));
    out.pairs("Biggest bet",        F::moneyOrDash(bs.maxAmtBetOneBet),
              "Biggest win",        F::moneyOrDash(bs.maxAmtWinOneBet),
              StatsStyle::Plain, StatsStyle::Lose);
    out.pair ("Biggest loss",       F::moneyOrDash(bs.maxAmtLoseOneBet),
              StatsStyle::Win);

    if (!session)
    {
        sessionsSection(out, ts.sessionHistory);
    }
    return out;
}

//----------------------------------------------------------------

namespace {

// Ways two dice can fall to make each total, 2 through 12.
constexpr unsigned WaysToRoll[13] = {0, 0, 1, 2, 3, 4, 5, 6, 5, 4, 3, 2, 1};
constexpr unsigned long long WaysInAll = 36;

// Ways to roll each easy way, for 4, 6, 8, 10 (indexed by the number).
constexpr unsigned EasyWays[11] = {0, 0, 0, 0, 2, 0, 4, 0, 4, 0, 2};

// The two graphs side by side, a row for each number.
void
diceGraphs(StatsLines& out,
           const std::array<Craps::Counter, 13>& all,
           const std::array<Craps::Counter, 13>& whilePoint)
{
    using namespace StatsLayout;

    auto totalOf = [](const std::array<Craps::Counter, 13>& a)
    {
        unsigned long long t = 0;
        for (unsigned n = 2; n <= 12; n++) t += a[n].count();
        return t;
    };
    auto maxOf = [](const std::array<Craps::Counter, 13>& a)
    {
        unsigned long long m = 0;
        for (unsigned n = 2; n <= 12; n++)
            if (a[n].count() > m) m = a[n].count();
        return m;
    };
    auto barFor = [](const std::array<Craps::Counter, 13>& a, unsigned n,
                     unsigned long long total, unsigned long long most)
    {
        StatsBar b;
        b.label    = std::to_string(n);
        b.count    = F::countOrDash(a[n].count());
        b.share    = F::percent(a[n].count(), total);
        b.expected = F::percent(WaysToRoll[n], WaysInAll);
        b.fraction = (most == 0) ? 0.0
                                 : static_cast<double>(a[n].count()) /
                                   static_cast<double>(most);
        return b;
    };

    const unsigned long long totAll = totalOf(all);
    const unsigned long long totPnt = totalOf(whilePoint);
    const unsigned long long maxAll = maxOf(all);
    const unsigned long long maxPnt = maxOf(whilePoint);

    auto head = [](int origin, const char* label)
    {
        return std::vector<StatsCell>{
            {label, origin, false, StatsStyle::Bold}};
    };
    auto columns = [](int origin)
    {
        return std::vector<StatsCell>{
            {"No.",    origin,                 false, StatsStyle::Dim},
            {"Count",  origin + GraphCountEnd, true,  StatsStyle::Dim},
            {"Actual", origin + GraphShareEnd, true,  StatsStyle::Dim},
            {"Exp'd",  origin + GraphExpEnd,   true,  StatsStyle::Dim}};
    };

    auto both = head(GraphLeftCol,
                     ("All Rolls (" + F::count(totAll) + ")").c_str());
    both.push_back({"While a Point Is On (" + F::count(totPnt) + ")",
                    GraphRightCol, false, StatsStyle::Bold});
    out.cells(std::move(both));

    auto cols = columns(GraphLeftCol);
    for (auto& c : columns(GraphRightCol)) cols.push_back(std::move(c));
    out.cells(std::move(cols));

    for (unsigned n = 2; n <= 12; n++)
    {
        out.bars(barFor(all,        n, totAll, maxAll),
                 barFor(whilePoint, n, totPnt, maxPnt));
    }
}

} // namespace

//----------------------------------------------------------------

StatsLines
StatsReports::tableDice(const Ctrl::TableStatsSnapshot& snap, StatsView view)
{
    const bool session = (view == StatsView::Session);
    const Craps::RollStats& rs =
        (session ? snap.session : snap.alltime).rollStats;

    StatsLines out;
    if (session && snap.fromFile)
    {
        out.note(NotInPlay).blank();
    }

    diceGraphs(out, rs.numberCounts, rs.pointNumberCounts);

    out.blank();

    // Hard ways on the left and the dice probabilities on the right,
    // line by line.
    std::vector<Row> left, right;

    left.push_back({{"Hard Ways", 2, false, StatsStyle::Bold}});
    left.push_back({
        {"Number",   2,  false, StatsStyle::Dim},
        {"Hard way", 17, true,  StatsStyle::Dim},
        {"Easy way", 27, true,  StatsStyle::Dim},
        {"Seven",    35, true,  StatsStyle::Dim},
        {"Win rate", 45, true,  StatsStyle::Dim},
        {"Expected", 55, true,  StatsStyle::Dim}});

    for (unsigned n : {4U, 6U, 8U, 10U})
    {
        const unsigned long long hard  = rs.hardwayCounts[n].wins.count();
        const unsigned long long easy  = rs.hardwayEasy[n].count();
        const unsigned long long seven = rs.hardwaySeven[n].count();

        left.push_back({
            {std::to_string(n),               2,  false, StatsStyle::Plain},
            {F::countOrDash(hard),            17, true,  StatsStyle::Win},
            {F::countOrDash(easy),            27, true,  StatsStyle::Lose},
            {F::countOrDash(seven),           35, true,  StatsStyle::Lose},
            {F::percent(hard, hard + easy + seven), 45, true,
                                                     StatsStyle::Plain},
            {F::percent(1, 1 + EasyWays[n] + WaysToRoll[7]), 55, true,
                                                     StatsStyle::Dim}});
    }

    left.push_back({});
    for (const auto& text : F::wrap(
             "Expected rates are for fair dice, from the 36 ways two dice "
             "can fall. A hard way wins when it comes before the easy way "
             "or a seven.", 52))
    {
        left.push_back({{text, 2, false, StatsStyle::Dim}});
    }

    right.push_back({{"Dice Probabilities", 62, false, StatsStyle::Bold}});
    right.push_back({
        {"Sum",   62, false, StatsStyle::Dim},
        {"Ways",  72, true,  StatsStyle::Dim},
        {"Prob.", 79, true,  StatsStyle::Dim}});
    for (unsigned n = 2; n <= 12; n++)
    {
        right.push_back({
            {std::to_string(n),                       62, false, StatsStyle::Plain},
            {std::to_string(WaysToRoll[n]),           72, true,  StatsStyle::Plain},
            {std::to_string(WaysToRoll[n]) + "/36",   79, true,  StatsStyle::Plain}});
    }

    zipRows(out, std::move(left), std::move(right));
    return out;
}

//----------------------------------------------------------------

StatsLines
StatsReports::tableStreaks(const Ctrl::TableStatsSnapshot& snap, StatsView view)
{
    const bool session = (view == StatsView::Session);
    const Craps::RollStats& rs =
        (session ? snap.session : snap.alltime).rollStats;

    // The streak in progress is only known for the session of a table in
    // play. It is not saved.
    const bool showNow = session && !snap.fromFile;

    StatsLines out;
    if (session && snap.fromFile)
    {
        out.note(NotInPlay).blank();
    }

    constexpr int LabelCol = 56;
    constexpr int ValueEnd = 95;

    std::vector<Row> left, right;

    // Left: each number
    left.push_back({{"Numbers", 2, false, StatsStyle::Bold}});
    Row head = {{"Number",      2,  false, StatsStyle::Dim},
                {"Longest run", 19, true,  StatsStyle::Dim}};
    if (showNow) head.push_back({"Now", 26, true, StatsStyle::Dim});
    head.push_back({"Longest drought", 44, true, StatsStyle::Dim});
    if (showNow) head.push_back({"Now", 51, true, StatsStyle::Dim});
    left.push_back(std::move(head));

    for (unsigned n = 2; n <= 12; n++)
    {
        Row row = {{std::to_string(n), 2, false, StatsStyle::Plain},
                   {F::countOrDash(rs.numberCounts[n].longest()), 19, true,
                    StatsStyle::Plain}};
        if (showNow)
            row.push_back({F::countOrDash(rs.numberCounts[n].run()), 26,
                           true, StatsStyle::Dim});
        row.push_back({F::countOrDash(rs.droughts[n].longest()), 44, true,
                       StatsStyle::Plain});
        if (showNow)
            row.push_back({F::countOrDash(rs.droughts[n].run()), 51, true,
                           StatsStyle::Dim});
        left.push_back(std::move(row));
    }

    left.push_back({});
    for (const auto& text : F::wrap(
             "A run is the most times in a row a number came. A drought is "
             "the most rolls in a row without it. For 7, the drought is the "
             "longest stretch with no seven." +
             std::string(showNow ? " Now is the streak in progress." : ""),
             48))
    {
        left.push_back({{text, 2, false, StatsStyle::Dim}});
    }

    // Right: everything else
    auto heading = [&](const char* text)
    {
        right.push_back({{text, LabelCol, false, StatsStyle::Bold}});
    };
    auto item = [&](const std::string& label, const Craps::Counter& c)
    {
        right.push_back({{label, LabelCol, false, StatsStyle::Plain},
                         {F::countOrDash(c.longest()), ValueEnd, true,
                          StatsStyle::Plain}});
    };

    heading("Hands");
    item("Most rolls by one shooter",       rs.shooterCounts);
    item("Most points made by one shooter", rs.pointsMadeInHand);
    item("Most point rolls in a row",       rs.pointRolls);
    right.push_back({});

    heading("Pass Line");
    item("Wins in a row",   rs.passLineWins);
    item("Losses in a row", rs.passLineLose);
    right.push_back({});

    heading("Field Bet");
    item("Wins in a row",   rs.fieldBetWins);
    item("Losses in a row", rs.fieldBetLose);
    right.push_back({});

    heading("Hard Ways");
    for (unsigned n : {4U, 6U, 8U, 10U})
    {
        item("Hard " + std::to_string(n) + " wins in a row",
             rs.hardwayCounts[n].wins);
    }
    right.push_back({});

    heading("Come Out Rolls");
    item("Come out rolls in a row",     rs.comeOutRolls);
    item("Naturals (pass wins) in a row", rs.passWinsComeOut);
    item("Craps (pass losses) in a row",  rs.passLoseComeOut);
    item("Sevens in a row",   rs.sevensOnComeOutRoll);
    item("Elevens in a row",  rs.elevensOnComeOutRoll);
    item("Twos in a row",     rs.twosOnComeOutRoll);
    item("Threes in a row",   rs.threesOnComeOutRoll);
    item("Twelves in a row",  rs.twelvesOnComeOutRoll);

    zipRows(out, std::move(left), std::move(right));
    return out;
}

//----------------------------------------------------------------

namespace {

// The roll grid: newest first, down a column and then across.
constexpr std::size_t GridRows = 15;
constexpr std::size_t GridCols = 8;
static_assert(GridRows * GridCols == Craps::RollRecorder::Capacity);

// Chi-square limit for 10 degrees of freedom (11 totals) at 95%.
constexpr double ChiSquareLimit = 18.307;
constexpr std::size_t FewestRollsToJudge = 30;

std::string
rollText(const Craps::RollRecord& r)
{
    return std::to_string(r.d1 + r.d2) + "(" + std::to_string(r.d1) + "," +
           std::to_string(r.d2) + ")";
}

StatsStyle
rollStyle(const Craps::RollRecord& r)
{
    if (r.sevenOut)       return StatsStyle::RollSevenOut;
    if (r.passLineWinner) return StatsStyle::RollPassWin;
    if (r.point)          return StatsStyle::RollPoint;
    return StatsStyle::Plain;
}

// "7", "7, 8" or "7, 8+" for several: the numbers with this count.
std::string
numbersWith(const std::array<unsigned, 13>& counts, unsigned target)
{
    std::string out;
    unsigned shown = 0;
    bool more = false;
    for (unsigned n = 2; n <= 12; n++)
    {
        if (counts[n] != target) continue;
        if (shown == 2) { more = true; break; }
        if (shown > 0) out += ", ";
        out += std::to_string(n);
        shown++;
    }
    return out + (more ? "+" : "");
}

} // namespace

//----------------------------------------------------------------

StatsLines
StatsReports::rollHistory(const std::deque<Craps::RollRecord>& rolls,
                          bool tableInPlay, StatsView view)
{
    StatsLines out;

    if (view != StatsView::Session)
    {
        out.note("Roll history is kept for the current session only. "
                 "Press Tab for the Session view.");
        return out;
    }
    if (!tableInPlay)
    {
        out.note("Roll history is kept only for the table in play.");
        return out;
    }
    if (rolls.empty())
    {
        out.note("No rolls yet this session.");
        return out;
    }

    const std::size_t shown = std::min(rolls.size(), Craps::RollRecorder::Capacity);

    // Counts of each total, and when each was last seen.
    std::array<unsigned, 13> counts{};
    std::array<long, 13>     lastSeen;
    lastSeen.fill(-1);
    unsigned sevenOuts = 0, passWins = 0, points = 0;
    for (std::size_t i = 0; i < shown; i++)
    {
        const Craps::RollRecord& r = rolls[i];
        const unsigned n = r.d1 + r.d2;
        if (n < 2 || n > 12) continue;
        counts[n]++;
        if (lastSeen[n] < 0) lastSeen[n] = static_cast<long>(i);
        if (r.sevenOut)       sevenOuts++;
        if (r.passLineWinner) passWins++;
        if (r.point)          points++;
    }

    unsigned most = 0, least = ~0U;
    for (unsigned n = 2; n <= 12; n++)
    {
        most  = std::max(most,  counts[n]);
        least = std::min(least, counts[n]);
    }

    double chi = 0.0;
    for (unsigned n = 2; n <= 12; n++)
    {
        const double expected =
            static_cast<double>(shown) * WaysToRoll[n] / WaysInAll;
        const double d = counts[n] - expected;
        chi += d * d / expected;
    }

    // Left: the grid, then the distribution
    std::vector<Row> left, right;

    left.push_back({
        {"Rolls this session, newest first", 2, false, StatsStyle::Bold},
        {"Read down, then to the next column", 79, true, StatsStyle::Dim}});

    for (std::size_t row = 0; row < GridRows; row++)
    {
        Row cells;
        for (std::size_t col = 0; col < GridCols; col++)
        {
            const std::size_t i = col * GridRows + row;
            if (i >= shown) break;
            cells.push_back({rollText(rolls[i]),
                             static_cast<int>(8 + col * 10), true,
                             rollStyle(rolls[i])});
        }
        left.push_back(std::move(cells));
    }
    left.push_back({});

    left.push_back({{"These " + F::count(shown) + " rolls compared with " 
                     "fair dice", 2, false, StatsStyle::Bold}});
    left.push_back({
        {"No.",       2,  false, StatsStyle::Dim},
        {"Count",     33, true,  StatsStyle::Dim},
        {"Actual",    41, true,  StatsStyle::Dim},
        {"Exp'd",     48, true,  StatsStyle::Dim},
        {"Dev.",      55, true,  StatsStyle::Dim},
        {"Last seen", 66, true,  StatsStyle::Dim}});

    for (unsigned n = 2; n <= 12; n++)
    {
        const double actualPct = 100.0 * counts[n] / static_cast<double>(shown);
        const double expectPct = 100.0 * WaysToRoll[n] / WaysInAll;
        const std::string seen =
            lastSeen[n] < 0  ? std::string(F::Dash)
          : lastSeen[n] == 0 ? std::string("now")
                             : std::to_string(lastSeen[n]) + " ago";

        left.push_back({
            {std::to_string(n), 2, false, StatsStyle::Plain},
            {F::bar(most == 0 ? 0.0 : static_cast<double>(counts[n]) / most,
                    StatsLayout::GraphBarWidth), 6, false,
             StatsStyle::Bold},
            {F::countOrDash(counts[n]),                33, true, StatsStyle::Plain},
            {F::percent(counts[n], shown),             41, true, StatsStyle::Plain},
            {F::percent(WaysToRoll[n], WaysInAll),     48, true, StatsStyle::Dim},
            {F::signedPoints(actualPct - expectPct),   55, true, StatsStyle::Plain},
            {seen,                                     66, true, StatsStyle::Plain}});
    }

    // Right: the legend beside the grid, then the summary and the fairness
    // of the dice beside the distribution.
    constexpr int LegendCol  = 84;
    constexpr int PanelLabel = 70;
    constexpr int PanelValue = 95;

    right.push_back({});
    right.push_back({{"Colors", LegendCol, false, StatsStyle::Bold}});
    right.push_back({{"Seven out",     LegendCol, false, StatsStyle::RollSevenOut}});
    right.push_back({{"Pass line win", LegendCol, false, StatsStyle::RollPassWin}});
    right.push_back({{"Point set",     LegendCol, false, StatsStyle::RollPoint}});
    right.push_back({{"Other roll",    LegendCol, false, StatsStyle::Plain}});
    // Down to the distribution heading, which is 17 lines below the first
    while (right.size() < 1 + GridRows + 1) right.push_back({});

    auto panel = [&](const std::string& label, const std::string& value)
    {
        right.push_back({{label, PanelLabel, false, StatsStyle::Plain},
                         {value, PanelValue, true,  StatsStyle::Plain}});
    };
    right.push_back({{"Summary", PanelLabel, false, StatsStyle::Bold}});
    panel("Rolls shown",     F::count(shown));
    panel("Seven-outs",      F::countOrDash(sevenOuts));
    panel("Pass line wins",  F::countOrDash(passWins));
    panel("Points set",      F::countOrDash(points));
    panel("Most rolled",     numbersWith(counts, most)  + " (" +
                             F::count(most) + ")");
    panel("Least rolled",    numbersWith(counts, least) + " (" +
                             F::count(least) + ")");
    right.push_back({});
    right.push_back({{"Fair dice?", PanelLabel, false, StatsStyle::Bold}});

    std::string verdict;
    if (shown < FewestRollsToJudge)
    {
        verdict = "Too few rolls to judge.";
    }
    else
    {
        char buf[64];
        std::snprintf(buf, sizeof buf, "Chi-square %.1f (limit %.1f): ",
                      chi, ChiSquareLimit);
        verdict = std::string(buf) +
                  (chi <= ChiSquareLimit ? "normal variation."
                                         : "unusual for fair dice.");
    }
    for (const auto& text : F::wrap(verdict, 26))
    {
        right.push_back({{text, PanelLabel, false, StatsStyle::Dim}});
    }

    zipRows(out, std::move(left), std::move(right));
    return out;
}

//----------------------------------------------------------------

StatsLines
StatsReports::playerOverview(const Ctrl::PlayerStatsSnapshot& snap,
                             StatsView view)
{
    const bool session = (view == StatsView::Session);
    const Craps::PlayerStats& ps = session ? snap.session : snap.alltime;
    const Craps::BetStats&    bs = ps.betStats;

    StatsLines out;
    if (session && snap.fromFile)
    {
        out.note(NotInPlay).blank();
    }

    const long long net = diff(bs.totAmtWinsAllBets, bs.totAmtLoseAllBets);

    out.heading("Results");
    out.pairs("Net result",
              bs.totNumBetsAllBets == 0 ? std::string(F::Dash)
                                        : F::signedMoney(net),
              "Bets decided", F::countOrDash(bs.totNumBetsAllBets),
              resultStyle(net));
    out.pairs("Bets won",  F::countOrDash(bs.totNumWinsAllBets),
              "Bets lost", F::countOrDash(bs.totNumLoseAllBets),
              StatsStyle::Win, StatsStyle::Lose);
    out.pair ("Win rate",
              F::percent(bs.totNumWinsAllBets,
                         static_cast<unsigned long long>(bs.totNumWinsAllBets) +
                         bs.totNumLoseAllBets));

    out.blank().heading("Money");
    out.pairs("Amount wagered", F::moneyOrDash(bs.totAmtAllBets),
              "Biggest bet",    F::moneyOrDash(bs.maxAmtBetOneBet));
    out.pairs("Total won",      F::moneyOrDash(bs.totAmtWinsAllBets),
              "Total lost",     F::moneyOrDash(bs.totAmtLoseAllBets),
              StatsStyle::Win, StatsStyle::Lose);
    out.pairs("Biggest win",    F::moneyOrDash(bs.maxAmtWinOneBet),
              "Biggest loss",   F::moneyOrDash(bs.maxAmtLoseOneBet),
              StatsStyle::Win, StatsStyle::Lose);
    out.pairs("Average bet",
              F::average(bs.totAmtAllBets, bs.totNumBetsAllBets),
              "Return on wagered",
              F::signedPercent(net, bs.totAmtAllBets), StatsStyle::Plain,
              resultStyle(net));
    out.pairs("Average win",
              F::average(bs.totAmtWinsAllBets, bs.totNumWinsAllBets),
              "Average loss",
              F::average(bs.totAmtLoseAllBets, bs.totNumLoseAllBets),
              StatsStyle::Win, StatsStyle::Lose);

    if (!session)
    {
        sessionsSection(out, ps.sessionHistory);
    }
    return out;
}

//----------------------------------------------------------------

namespace {

// Repeaters: how many runs ended with each number of hits.
constexpr int RepZeroEnd   = 11;
constexpr int RepHitsStep  = 6;      // Hits 1 to 9 end at 17, 23, ... 65
constexpr unsigned RepHitsShown = 9; // Then "10+"
constexpr int RepRunsEnd   = 79;
constexpr int RepAvgEnd    = 86;
constexpr int RepBestEnd   = 93;

void
repeatersBlock(StatsLines& out, const std::string& title,
               const Craps::Repeaters& reps, const Craps::DiceNums& numbers,
               bool showZero)
{
    out.heading(title);

    Row head = {{"Number", 2, false, StatsStyle::Dim},
                {showZero ? "0" : "", RepZeroEnd, true, StatsStyle::Dim}};
    for (unsigned h = 1; h <= RepHitsShown; h++)
        head.push_back({std::to_string(h), RepZeroEnd + RepHitsStep * int(h),
                        true, StatsStyle::Dim});
    head.push_back({"10+", RepZeroEnd + RepHitsStep * int(RepHitsShown + 1),
                    true, StatsStyle::Dim});
    head.push_back({"Runs", RepRunsEnd, true, StatsStyle::Dim});
    head.push_back({"Avg",  RepAvgEnd,  true, StatsStyle::Dim});
    head.push_back({"Best", RepBestEnd, true, StatsStyle::Dim});
    out.cells(std::move(head));

    for (const unsigned n : numbers)
    {
        const auto& b = reps.buckets(n);

        unsigned long long runs = 0, hits = 0, over = 0;
        unsigned best = 0;
        for (const auto& [h, times] : b)
        {
            runs += times;
            hits += static_cast<unsigned long long>(h) * times;
            if (times > 0) best = std::max(best, h);
            if (h > RepHitsShown) over += times;
        }

        auto cell = [&](unsigned long long v, int end)
        {
            return StatsCell{F::countOrDash(v), end, true,
                             v == 0 ? StatsStyle::Dim : StatsStyle::Plain};
        };

        Row row = {{std::to_string(n), 2, false, StatsStyle::Plain}};
        if (showZero) row.push_back(cell(reps.times(n, 0), RepZeroEnd));
        else          row.push_back({"", RepZeroEnd, true, StatsStyle::Dim});
        for (unsigned h = 1; h <= RepHitsShown; h++)
            row.push_back(cell(reps.times(n, h), RepZeroEnd + RepHitsStep * int(h)));
        row.push_back(cell(over, RepZeroEnd + RepHitsStep * int(RepHitsShown + 1)));
        row.push_back(cell(runs, RepRunsEnd));
        row.push_back({F::ratio(hits, runs), RepAvgEnd, true,
                       StatsStyle::Plain});
        row.push_back({runs == 0 ? std::string(F::Dash) : std::to_string(best),
                       RepBestEnd, true, StatsStyle::Plain});
        out.cells(std::move(row));
    }
}

void
repeatersNotes(StatsLines& out, bool zeroNote)
{
    out.blank();
    std::string text =
        "Each count is how many runs ended with that many hits of the number. "
        "Avg is hits per run and Best is the most in one run.";
    if (zeroNote)
        text += " A 0 is a bet that lost before it won.";
    for (const auto& line : F::wrap(text, 94))
        out.cells({{line, 2, false, StatsStyle::Dim}});
}

} // namespace

//----------------------------------------------------------------

StatsLines
StatsReports::tableRepeaters(const Ctrl::TableStatsSnapshot& snap,
                             StatsView view)
{
    const bool session = (view == StatsView::Session);
    const Craps::RollStats& rs =
        (session ? snap.session : snap.alltime).rollStats;

    StatsLines out;
    if (session && snap.fromFile)
        out.note(NotInPlay).blank();

    repeatersBlock(out, "Point Repeaters  (any 7 ends the run)",
                   rs.pointRepeaters, Craps::NonSevenNums, false);
    out.blank();
    repeatersBlock(out, "Place Repeaters  (a seven out ends the run)",
                   rs.placeRepeaters, Craps::PointNums, true);
    repeatersNotes(out, true);
    return out;
}

//----------------------------------------------------------------

StatsLines
StatsReports::playerRepeaters(const Ctrl::PlayerStatsSnapshot& snap,
                              StatsView view)
{
    const bool session = (view == StatsView::Session);
    const Craps::PlayerStats& ps = session ? snap.session : snap.alltime;

    StatsLines out;
    if (session && snap.fromFile)
        out.note(NotInPlay).blank();

    repeatersBlock(out, "Pass Line And Come  (any 7 ends the run)",
                   ps.pointRepeaters, Craps::PointNums, false);
    out.blank();
    repeatersBlock(out, "Place Bets  (a seven out ends the run)",
                   ps.placeRepeaters, Craps::PointNums, true);
    out.blank();
    repeatersBlock(out, "Buy Bets  (a seven out ends the run)",
                   ps.buyRepeaters, Craps::PointNums, true);
    repeatersNotes(out, true);
    return out;
}

//----------------------------------------------------------------

namespace {

constexpr int LbLeftOrigin  = 2;
constexpr int LbRightOrigin = 50;

// Offsets from a block's origin, last column of each.
constexpr int LbWinsEnd = 13;
constexpr int LbLossEnd = 20;
constexpr int LbPctEnd  = 27;
constexpr int LbCol4End = 36;   // W Run (table) or Net (player)
constexpr int LbCol5End = 45;   // L Run (table) or Odds (player)

struct LineBetNames
{
    const char* title;
    BetName name;
};

constexpr LineBetNames LineBetBlocks[4] = {
    {"Pass Line",  BetName::PassLine},
    {"Don't Pass", BetName::DontPass},
    {"Come",       BetName::Come},
    {"Don't Come", BetName::DontCome}
};

Row
lbHead(int x, bool money)
{
    return {{"",                    x,               false, StatsStyle::Dim},
            {"Wins",   x + LbWinsEnd, true, StatsStyle::Dim},
            {"Losses", x + LbLossEnd, true, StatsStyle::Dim},
            {"Win %",  x + LbPctEnd,  true, StatsStyle::Dim},
            {money ? "Net"  : "W Run", x + LbCol4End, true, StatsStyle::Dim},
            {money ? "Odds" : "L Run", x + LbCol5End, true, StatsStyle::Dim}};
}

// One row of a table block.
Row
tableLbRow(int x, const std::string& label, unsigned wins, unsigned losses,
           const std::string& winRun, const std::string& loseRun)
{
    return {{label, x, false, StatsStyle::Plain},
            {F::countOrDash(wins),   x + LbWinsEnd, true, StatsStyle::Plain},
            {F::countOrDash(losses), x + LbLossEnd, true, StatsStyle::Plain},
            {F::percent(wins, static_cast<unsigned long long>(wins) + losses),
                                     x + LbPctEnd,  true, StatsStyle::Plain},
            {winRun,  x + LbCol4End, true, StatsStyle::Plain},
            {loseRun, x + LbCol5End, true, StatsStyle::Plain}};
}

std::vector<Row>
tableLbBlock(int x, const char* title, const std::array<Craps::PointCounts, 11>& pnts,
             const Craps::Counter& outWins, const Craps::Counter& outLose)
{
    std::vector<Row> rows;
    rows.push_back({{title, x, false, StatsStyle::Bold}});
    rows.push_back(lbHead(x, false));
    rows.push_back(tableLbRow(x, "Come out", outWins.count(), outLose.count(),
                              F::countOrDash(outWins.longest()),
                              F::countOrDash(outLose.longest())));
    unsigned wins = outWins.count(), losses = outLose.count();
    for (const unsigned p : PointNumbers)
    {
        const auto& pc = pnts[p];
        rows.push_back(tableLbRow(x, std::to_string(p), pc.wins.count(),
                                  pc.lose.count(),
                                  F::countOrDash(pc.wins.longest()),
                                  F::countOrDash(pc.lose.longest())));
        wins   += pc.wins.count();
        losses += pc.lose.count();
    }
    Row total = tableLbRow(x, "Total", wins, losses, "", "");
    total[0].style = StatsStyle::Bold;
    rows.push_back(std::move(total));
    return rows;
}

// A bet's money result and the part of it that was odds.
std::string
lbMoney(const Craps::BetOutcomeStats& o, bool odds)
{
    const long long net = odds ? diff(o.wins.oddsAmount, o.losses.oddsAmount)
                               : diff(o.wins.amount,     o.losses.amount);
    if (o.wins.count + o.losses.count == 0) return F::Dash;
    return F::signedMoney(net);
}

StatsStyle
lbStyle(const Craps::BetOutcomeStats& o)
{
    return resultStyle(diff(o.wins.amount, o.losses.amount));
}

Row
playerLbRow(int x, const std::string& label, const Craps::BetOutcomeStats& o,
            bool bold = false)
{
    const StatsStyle st = lbStyle(o);
    return {{label, x, false, bold ? StatsStyle::Bold : StatsStyle::Plain},
            {F::countOrDash(o.wins.count),   x + LbWinsEnd, true, StatsStyle::Plain},
            {F::countOrDash(o.losses.count), x + LbLossEnd, true, StatsStyle::Plain},
            {F::percent(o.wins.count,
                        static_cast<unsigned long long>(o.wins.count) +
                        o.losses.count),     x + LbPctEnd,  true, StatsStyle::Plain},
            {lbMoney(o, false), x + LbCol4End, true, st},
            {lbMoney(o, true),  x + LbCol5End, true,
             o.wins.oddsAmount == 0 && o.losses.oddsAmount == 0
                 ? StatsStyle::Dim
                 : resultStyle(diff(o.wins.oddsAmount, o.losses.oddsAmount))}};
}

std::vector<Row>
playerLbBlock(int x, const char* title, BetName name,
              const Craps::BetStats& bs)
{
    std::vector<Row> rows;
    rows.push_back({{title, x, false, StatsStyle::Bold}});
    rows.push_back(lbHead(x, true));
    rows.push_back(playerLbRow(x, "Come out",
                               bs.tally(name, Craps::BetScope::ComeOut)));
    for (const unsigned p : PointNumbers)
        rows.push_back(playerLbRow(x, std::to_string(p),
                                   bs.tallyPoint(name, p)));
    rows.push_back(playerLbRow(x, "Total", bs.tally(name), true));
    return rows;
}

void
lbNotes(StatsLines& out, const std::string& text)
{
    out.blank();
    for (const auto& line : F::wrap(text, 94))
        out.cells({{line, 2, false, StatsStyle::Dim}});
}

// Four blocks, two to a line: the do side and the don't side.
void
lbLayout(StatsLines& out, std::vector<Row> passLine, std::vector<Row> dontPass,
         std::vector<Row> come, std::vector<Row> dontCome)
{
    zipRows(out, std::move(passLine), std::move(dontPass));
    out.blank();
    zipRows(out, std::move(come), std::move(dontCome));
}

} // namespace

//----------------------------------------------------------------

StatsLines
StatsReports::tableLineBets(const Ctrl::TableStatsSnapshot& snap,
                            StatsView view)
{
    const bool session = (view == StatsView::Session);
    const Craps::RollStats& rs =
        (session ? snap.session : snap.alltime).rollStats;

    StatsLines out;
    if (session && snap.fromFile)
        out.note(NotInPlay).blank();

    constexpr int L = LbLeftOrigin, R = LbRightOrigin;
    lbLayout(out,
        tableLbBlock(L, "Pass Line",  rs.passPntCnts,     rs.passWinsComeOut,     rs.passLoseComeOut),
        tableLbBlock(R, "Don't Pass", rs.dontPassPntCnts, rs.dontPassWinsComeOut, rs.dontPassLoseComeOut),
        tableLbBlock(L, "Come",       rs.comePntCnts,     rs.comeWinsComeOut,     rs.comeLoseComeOut),
        tableLbBlock(R, "Don't Come", rs.dontComePntCnts, rs.dontComeWinsComeOut, rs.dontComeLoseComeOut));

    lbNotes(out,
        "What each bet would have done had it been made every time, whether "
        "or not anyone bet. A row is the number a bet was decided on, or the "
        "come out. W Run and L Run are the most wins or losses in a row. A 12 "
        "on the come out is a push for Don't Pass and Don't Come and is not "
        "counted.");
    return out;
}

//----------------------------------------------------------------

StatsLines
StatsReports::playerLineBets(const Ctrl::PlayerStatsSnapshot& snap,
                             StatsView view)
{
    const bool session = (view == StatsView::Session);
    const Craps::BetStats& bs =
        (session ? snap.session : snap.alltime).betStats;

    StatsLines out;
    if (session && snap.fromFile)
        out.note(NotInPlay).blank();

    constexpr int L = LbLeftOrigin, R = LbRightOrigin;
    lbLayout(out,
        playerLbBlock(L, LineBetBlocks[0].title, LineBetBlocks[0].name, bs),
        playerLbBlock(R, LineBetBlocks[1].title, LineBetBlocks[1].name, bs),
        playerLbBlock(L, LineBetBlocks[2].title, LineBetBlocks[2].name, bs),
        playerLbBlock(R, LineBetBlocks[3].title, LineBetBlocks[3].name, bs));

    lbNotes(out,
        "This player's bets, decided on the number in the row or on the come "
        "out. Net is the money won less the money lost, odds included. Odds is "
        "the part of Net that came from odds.");
    return out;
}

//----------------------------------------------------------------

namespace {

// Props and hardways: one grid for both kinds of subject.
// Wins has room for a five digit count with commas after the longest label,
// "Any 7 or 11".
constexpr int PhWinsEnd = 18;
constexpr int PhLossEnd = 28;
constexpr int PhPctEnd  = 37;
constexpr int PhC4End   = 48;
constexpr int PhC5End   = 59;
constexpr int PhC6End   = 69;
constexpr int PhC7End   = 79;
constexpr int PhOnCol   = 65;   // "Wins on" text of the one roll bets

struct PropBet
{
    const char*          label;
    BetName              name;
    const Craps::DiceNums* wins;   // The rolls that win it
};

const PropBet PropBets[] = {
    {"Field",       BetName::Field,    &Craps::FieldNums},
    {"Any Craps",   BetName::AnyCraps, &Craps::CrapsNums},
    {"Any Seven",   BetName::AnySeven, nullptr},
    {"Any 7 or 11", BetName::Any711,   &Craps::NaturalNums},
    {"C & E",       BetName::CandE,    &Craps::BookEnds},
    {"Horn",        BetName::Horn,     &Craps::BookEnds},
    {"World",       BetName::World,    &Craps::WorldNums}
};

std::string
phWinsOn(const PropBet& b)
{
    std::vector<unsigned> v;
    if (b.wins) v.assign(b.wins->begin(), b.wins->end());
    else        v = {7};
    std::sort(v.begin(), v.end());
    std::string text;
    for (const unsigned n : v)
        text += (text.empty() ? "" : ", ") + std::to_string(n);
    return text;
}

StatsCell
phCell(const std::string& text, int end, StatsStyle st = StatsStyle::Plain)
{
    return {text, end, true, st};
}

Row
phHead(const std::string& first, const std::string& c4, const std::string& c5,
       const std::string& c6, const std::string& c7)
{
    Row r = {{first, 2, false, StatsStyle::Dim},
             phCell("Wins",   PhWinsEnd, StatsStyle::Dim),
             phCell("Losses", PhLossEnd, StatsStyle::Dim),
             phCell("Win %",  PhPctEnd,  StatsStyle::Dim),
             phCell(c4, PhC4End, StatsStyle::Dim),
             phCell(c5, PhC5End, StatsStyle::Dim)};
    if (!c6.empty()) r.push_back(phCell(c6, PhC6End, StatsStyle::Dim));
    if (!c7.empty()) r.push_back(phCell(c7, PhC7End, StatsStyle::Dim));
    return r;
}

std::string
phPct(unsigned long long wins, unsigned long long losses)
{
    return F::percent(wins, wins + losses);
}

void
phNote(StatsLines& out, const std::string& text)
{
    out.blank();
    for (const auto& line : F::wrap(text, 94))
        out.cells({{line, 2, false, StatsStyle::Dim}});
}

// Money columns of a player's bet.
std::string
phNet(const Craps::BetOutcomeStats& o)
{
    if (o.wins.count + o.losses.count == 0) return F::Dash;
    return F::signedMoney(diff(o.wins.amount, o.losses.amount));
}

Gen::Money
phWagered(const Craps::BetOutcomeStats& o)
{
    return o.wins.amountBet + o.losses.amountBet;
}

} // namespace

//----------------------------------------------------------------

StatsLines
StatsReports::tablePropsHard(const Ctrl::TableStatsSnapshot& snap,
                             StatsView view)
{
    const bool session = (view == StatsView::Session);
    const Craps::RollStats& rs =
        (session ? snap.session : snap.alltime).rollStats;

    StatsLines out;
    if (session && snap.fromFile)
        out.note(NotInPlay).blank();

    out.cells({{"Hard Ways", 2, false, StatsStyle::Bold}});
    out.cells(phHead("Number", "W Run", "Lost easy", "Lost 7", ""));
    unsigned long long totWins = 0, totLoss = 0, totEasy = 0, totSeven = 0;
    for (const unsigned n : {4U, 6U, 8U, 10U})
    {
        const auto& pc = rs.hardwayCounts[n];
        const auto lost = rs.simulatedHardwayLosses(n);
        totWins  += pc.wins.count();
        totLoss  += pc.lose.count();
        totEasy  += lost.easy;
        totSeven += lost.seven;
        out.cells({{std::to_string(n), 2, false, StatsStyle::Plain},
                   phCell(F::countOrDash(pc.wins.count()), PhWinsEnd),
                   phCell(F::countOrDash(pc.lose.count()), PhLossEnd),
                   phCell(phPct(pc.wins.count(), pc.lose.count()), PhPctEnd),
                   phCell(F::countOrDash(pc.wins.longest()), PhC4End),
                   phCell(F::countOrDash(lost.easy),  PhC5End),
                   phCell(F::countOrDash(lost.seven), PhC6End)});
    }
    out.cells({{"Total", 2, false, StatsStyle::Bold},
               phCell(F::countOrDash(totWins), PhWinsEnd),
               phCell(F::countOrDash(totLoss), PhLossEnd),
               phCell(phPct(totWins, totLoss), PhPctEnd),
               phCell("", PhC4End),
               phCell(F::countOrDash(totEasy),  PhC5End),
               phCell(F::countOrDash(totSeven), PhC6End)});

    out.blank();
    out.cells({{"One Roll Bets", 2, false, StatsStyle::Bold}});
    Row head = phHead("Bet", "W Run", "L Run", "", "");
    head.push_back({"Wins on", PhOnCol, false, StatsStyle::Dim});
    out.cells(std::move(head));
    for (const auto& b : PropBets)
    {
        const auto wl = rs.simulatedCounts(b.name);
        const Craps::Counter* winRun  = nullptr;
        const Craps::Counter* loseRun = nullptr;
        switch (b.name)
        {
        case BetName::Field:
            winRun = &rs.fieldBetWins;       loseRun = &rs.fieldBetLose;
            break;
        case BetName::AnyCraps:
            winRun = &rs.anyCrapsBet.wins;   loseRun = &rs.anyCrapsBet.lose;
            break;
        case BetName::AnySeven:
            winRun = &rs.anySevenBet.wins;   loseRun = &rs.anySevenBet.lose;
            break;
        case BetName::Any711:
            winRun = &rs.any711Bet.wins;     loseRun = &rs.any711Bet.lose;
            break;
        case BetName::CandE:
        case BetName::Horn:
            winRun = &rs.bookEndsBet.wins;   loseRun = &rs.bookEndsBet.lose;
            break;
        case BetName::World:
            winRun = &rs.worldBet.wins;      loseRun = &rs.worldBet.lose;
            break;
        default:
            break;
        }
        out.cells({{b.label, 2, false, StatsStyle::Plain},
                   phCell(F::countOrDash(wl.wins),   PhWinsEnd),
                   phCell(F::countOrDash(wl.losses), PhLossEnd),
                   phCell(phPct(wl.wins, wl.losses), PhPctEnd),
                   phCell(winRun ? F::countOrDash(winRun->longest())
                                 : std::string(), PhC4End),
                   phCell(loseRun ? F::countOrDash(loseRun->longest())
                                  : std::string(), PhC5End),
                   {phWinsOn(b), PhOnCol, false, StatsStyle::Dim}});
    }

    phNote(out,
        "What each bet would have done had it been made every time, whether "
        "or not anyone bet. A hardway loses to the easy way of its number or "
        "to a seven. W Run and L Run are the most wins or losses in a row. "
        "Wins on lists the rolls that win a one roll bet.");
    return out;
}

//----------------------------------------------------------------

StatsLines
StatsReports::playerPropsHard(const Ctrl::PlayerStatsSnapshot& snap,
                              StatsView view)
{
    const bool session = (view == StatsView::Session);
    const Craps::BetStats& bs =
        (session ? snap.session : snap.alltime).betStats;

    StatsLines out;
    if (session && snap.fromFile)
        out.note(NotInPlay).blank();

    auto money = [](const Craps::BetOutcomeStats& o)
    {
        return resultStyle(diff(o.wins.amount, o.losses.amount));
    };

    out.cells({{"Hard Ways", 2, false, StatsStyle::Bold}});
    out.cells(phHead("Number", "Wagered", "Net", "Lost easy", "Lost 7"));
    for (const unsigned n : {4U, 6U, 8U, 10U})
    {
        const auto o    = bs.tallyPoint(BetName::Hardway, n);
        const auto lost = bs.tallyHardwayLosses(n);
        out.cells({{std::to_string(n), 2, false, StatsStyle::Plain},
                   phCell(F::countOrDash(o.wins.count),   PhWinsEnd),
                   phCell(F::countOrDash(o.losses.count), PhLossEnd),
                   phCell(phPct(o.wins.count, o.losses.count), PhPctEnd),
                   phCell(F::moneyOrDash(phWagered(o)), PhC4End),
                   phCell(phNet(o), PhC5End, money(o)),
                   phCell(F::countOrDash(lost.easy.count),  PhC6End),
                   phCell(F::countOrDash(lost.seven.count), PhC7End)});
    }
    {
        const auto o = bs.tally(BetName::Hardway);
        unsigned long long easy = 0, seven = 0;
        for (const unsigned n : {4U, 6U, 8U, 10U})
        {
            const auto lost = bs.tallyHardwayLosses(n);
            easy  += lost.easy.count;
            seven += lost.seven.count;
        }
        out.cells({{"Total", 2, false, StatsStyle::Bold},
                   phCell(F::countOrDash(o.wins.count),   PhWinsEnd),
                   phCell(F::countOrDash(o.losses.count), PhLossEnd),
                   phCell(phPct(o.wins.count, o.losses.count), PhPctEnd),
                   phCell(F::moneyOrDash(phWagered(o)), PhC4End),
                   phCell(phNet(o), PhC5End, money(o)),
                   phCell(F::countOrDash(easy),  PhC6End),
                   phCell(F::countOrDash(seven), PhC7End)});
    }

    out.blank();
    out.cells({{"One Roll Bets", 2, false, StatsStyle::Bold}});
    Row head = phHead("Bet", "Wagered", "Net", "", "");
    head.push_back({"Wins on", PhOnCol + 7, false, StatsStyle::Dim});
    out.cells(std::move(head));
    for (const auto& b : PropBets)
    {
        const auto o = bs.tally(b.name);
        out.cells({{b.label, 2, false, StatsStyle::Plain},
                   phCell(F::countOrDash(o.wins.count),   PhWinsEnd),
                   phCell(F::countOrDash(o.losses.count), PhLossEnd),
                   phCell(phPct(o.wins.count, o.losses.count), PhPctEnd),
                   phCell(F::moneyOrDash(phWagered(o)), PhC4End),
                   phCell(phNet(o), PhC5End, money(o)),
                   {phWinsOn(b), PhOnCol + 7, false, StatsStyle::Dim}});
    }

    phNote(out,
        "This player's bets. Net is the money won less the money lost. A "
        "hardway loses to the easy way of its number or to a seven. Wins on "
        "lists the rolls that win a one roll bet.");
    return out;
}

//----------------------------------------------------------------

namespace {

// The bets ledger: a row for every kind of bet.
constexpr int BlBetsEnd   = 18;
constexpr int BlWonEnd    = 25;
constexpr int BlLostEnd   = 32;
constexpr int BlPctEnd    = 39;
constexpr int BlWagerEnd  = 50;
constexpr int BlNetEnd    = 61;
constexpr int BlOddsEnd   = 71;
constexpr int BlRollsEnd  = 80;   // Average rolls, all decided bets
constexpr int BlWinRollsEnd  = 88;   // Average rolls, winning bets
constexpr int BlLoseRollsEnd = 95;   // Average rolls, losing bets

struct LedgerBet
{
    const char* label;
    BetName     name;
};

constexpr LedgerBet LedgerBets[] = {
    {"Pass Line",   BetName::PassLine},
    {"Come",        BetName::Come},
    {"Don't Pass",  BetName::DontPass},
    {"Don't Come",  BetName::DontCome},
    {"Place",       BetName::Place},
    {"Buy",         BetName::Buy},
    {"Lay",         BetName::Lay},
    {"Hardway",     BetName::Hardway},
    {"Field",       BetName::Field},
    {"Any Craps",   BetName::AnyCraps},
    {"Any Seven",   BetName::AnySeven},
    {"Any 7 or 11", BetName::Any711},
    {"C & E",       BetName::CandE},
    {"Horn",        BetName::Horn},
    {"World",       BetName::World}
};

// Average rolls a bet stayed up before it was decided.
std::string
blRolls(unsigned long long totDistance, unsigned long long decided)
{
    return F::ratio(totDistance, decided);
}

// The sum of the distances of the bets decided one way, and how many.
struct Distance
{
    unsigned long long won  = 0;   // Total rolls of the winning bets
    unsigned long long lost = 0;   // Total rolls of the losing bets
};

Row
blRow(const std::string& label, unsigned long long won, unsigned long long lost,
      Gen::Money wagered, long long net, long long oddsNet,
      const Distance& dist, bool bold)
{
    const unsigned long long decided = won + lost;
    const bool none = (decided == 0);
    return {{label, 2, false, bold ? StatsStyle::Bold : StatsStyle::Plain},
            {F::countOrDash(decided), BlBetsEnd,  true, StatsStyle::Plain},
            {F::countOrDash(won),     BlWonEnd,   true, StatsStyle::Plain},
            {F::countOrDash(lost),    BlLostEnd,  true, StatsStyle::Plain},
            {F::percent(won, decided), BlPctEnd,  true, StatsStyle::Plain},
            {F::moneyOrDash(wagered), BlWagerEnd, true, StatsStyle::Plain},
            {none ? std::string(F::Dash) : F::signedMoney(net), BlNetEnd, true,
             none ? StatsStyle::Plain : resultStyle(net)},
            {(none || oddsNet == 0) ? std::string(F::Dash)
                                    : F::signedMoney(oddsNet), BlOddsEnd,
             true, (none || oddsNet == 0) ? StatsStyle::Dim : resultStyle(oddsNet)},
            {none ? std::string(F::Dash)
                  : blRolls(dist.won + dist.lost, decided),
             BlRollsEnd, true, StatsStyle::Plain},
            {won == 0 ? std::string(F::Dash) : blRolls(dist.won, won),
             BlWinRollsEnd, true, StatsStyle::Plain},
            {lost == 0 ? std::string(F::Dash) : blRolls(dist.lost, lost),
             BlLoseRollsEnd, true, StatsStyle::Plain}};
}

StatsLines
betsLedger(const Craps::BetStats& bs, bool noteNotInPlay)
{
    StatsLines out;
    if (noteNotInPlay)
        out.note(NotInPlay).blank();

    out.cells({{"Bet", 2, false, StatsStyle::Dim},
               {"Bets",      BlBetsEnd,  true, StatsStyle::Dim},
               {"Won",       BlWonEnd,   true, StatsStyle::Dim},
               {"Lost",      BlLostEnd,  true, StatsStyle::Dim},
               {"Win %",     BlPctEnd,   true, StatsStyle::Dim},
               {"Wagered",   BlWagerEnd, true, StatsStyle::Dim},
               {"Net",       BlNetEnd,   true, StatsStyle::Dim},
               {"Odds Net",  BlOddsEnd,  true, StatsStyle::Dim},
               {"AvgRolls",  BlRollsEnd, true, StatsStyle::Dim},
               {"Winners",   BlWinRollsEnd,  true, StatsStyle::Dim},
               {"Losers",    BlLoseRollsEnd, true, StatsStyle::Dim}});

    long long oddsNetTot = 0;
    Distance distTot;
    for (const auto& b : LedgerBets)
    {
        const auto o = bs.tally(b.name);
        const long long oddsNet = diff(o.wins.oddsAmount, o.losses.oddsAmount);
        const Distance dist{o.wins.totDistance, o.losses.totDistance};
        oddsNetTot   += oddsNet;
        distTot.won  += dist.won;
        distTot.lost += dist.lost;
        out.cells(blRow(b.label, o.wins.count, o.losses.count,
                        o.wins.amountBet + o.losses.amountBet,
                        diff(o.wins.amount, o.losses.amount), oddsNet, dist,
                        false));
    }
    // Progressive bets have no odds and no distance, so they get a row of
    // their own, and the average rolls are taken over the other bets only.
    const auto prog = bs.tallyAllProgressive();
    {
        auto row = blRow("Progressive", prog.wins.count, prog.losses.count,
                         prog.wins.amountBet + prog.losses.amountBet,
                         diff(prog.wins.amount, prog.losses.amount), 0,
                         Distance{}, false);
        for (std::size_t i = 7; i < row.size(); ++i)
        {
            row[i].text  = F::Dash;
            row[i].style = StatsStyle::Dim;
        }
        out.cells(row);
    }

    auto total = blRow("All Bets", bs.totNumWinsAllBets, bs.totNumLoseAllBets,
                       bs.totAmtAllBets,
                       diff(bs.totAmtWinsAllBets, bs.totAmtLoseAllBets),
                       oddsNetTot, distTot, true);
    {
        const unsigned long long wonRest  = bs.totNumWinsAllBets - prog.wins.count;
        const unsigned long long lostRest = bs.totNumLoseAllBets - prog.losses.count;
        const unsigned long long rest     = wonRest + lostRest;
        total[8].text = rest  == 0 ? std::string(F::Dash)
                                   : blRolls(distTot.won + distTot.lost, rest);
        total[9].text = wonRest  == 0 ? std::string(F::Dash)
                                      : blRolls(distTot.won, wonRest);
        total[10].text = lostRest == 0 ? std::string(F::Dash)
                                       : blRolls(distTot.lost, lostRest);
    }
    out.cells(total);

    out.blank().heading("Biggest");
    out.pairs("Bet",  F::moneyOrDash(bs.maxAmtBetOneBet),
              "Win",  F::moneyOrDash(bs.maxAmtWinOneBet),
              StatsStyle::Plain, StatsStyle::Win);
    out.pairs("Loss", F::moneyOrDash(bs.maxAmtLoseOneBet),
              "Bet that stayed up", F::moneyOrDash(bs.maxAmtKeepOneBet),
              StatsStyle::Lose, StatsStyle::Plain);

    out.blank().heading("Most In One Roll");
    out.pairs("Bets on the table",   F::countOrDash(bs.numBetsOneRoll.max),
              "Money on the table",  F::moneyOrDash(bs.amtBetsOneRoll.max));
    out.pairs("Bets won",            F::countOrDash(bs.numBetsWinOneRoll.max),
              "Money won",           F::moneyOrDash(bs.amtBetsWinOneRoll.max),
              StatsStyle::Win, StatsStyle::Win);
    out.pairs("Bets lost",           F::countOrDash(bs.numBetsLoseOneRoll.max),
              "Money lost",          F::moneyOrDash(bs.amtBetsLoseOneRoll.max),
              StatsStyle::Lose, StatsStyle::Lose);
    out.pairs("Bets that stayed up", F::countOrDash(bs.numBetsKeepOneRoll.max),
              "Money that stayed up", F::moneyOrDash(bs.amtBetsKeepOneRoll.max));

    // No blank line: the page is full with the Progressive row
    for (const auto& line : F::wrap(
             "Bets is the number decided. Wagered includes odds. Odds Net is "
             "the part of Net that came from odds. AvgRolls is how long a "
             "bet stayed up; Winners and Losers split it by outcome.", 94))
        out.cells({{line, 2, false, StatsStyle::Dim}});
    return out;
}

} // namespace

//----------------------------------------------------------------

StatsLines
StatsReports::tableBets(const Ctrl::TableStatsSnapshot& snap, StatsView view)
{
    const bool session = (view == StatsView::Session);
    return betsLedger((session ? snap.session : snap.alltime).betStats,
                      session && snap.fromFile);
}

//----------------------------------------------------------------

StatsLines
StatsReports::playerBets(const Ctrl::PlayerStatsSnapshot& snap, StatsView view)
{
    const bool session = (view == StatsView::Session);
    return betsLedger((session ? snap.session : snap.alltime).betStats,
                      session && snap.fromFile);
}

//----------------------------------------------------------------

namespace {

// The progressive bets page: a row for every kind, then a grid of the bets
// that take a number.
constexpr int PgWlEnd[4]  = {18, 40, 62, 84};   // Won-Lost of each group
constexpr int PgNetEnd[4] = {28, 50, 72, 94};   // Net of each group

// The kinds list. The names run to 15 characters and the counts to five
// digits, with room between.
constexpr int PgListEnd[6] = {25, 33, 41, 50, 61, 72};  // Bets .. Net

std::string
wonLost(const Craps::BetOutcomeStats& o)
{
    if (o.wins.count + o.losses.count == 0) return std::string(F::Dash);
    return std::to_string(o.wins.count) + "-" + std::to_string(o.losses.count);
}

StatsLines
progressiveLedger(const Craps::BetStats& bs, bool noteNotInPlay,
                  bool forTable)
{
    using Craps::ProgressiveKind;
    namespace EPK = Craps::EnumProgressiveKind;

    StatsLines out;
    if (noteNotInPlay)
        out.note(NotInPlay).blank();

    // Put a ledger row's numbers in this page's columns
    auto fit = [](Row row)
    {
        row.resize(7);
        for (std::size_t i = 1; i < row.size(); ++i) row[i].col = PgListEnd[i - 1];
        return row;
    };

    out.cells({{"Bet", 2, false, StatsStyle::Dim},
               {"Bets",      PgListEnd[0], true, StatsStyle::Dim},
               {"Won",       PgListEnd[1], true, StatsStyle::Dim},
               {"Lost",      PgListEnd[2], true, StatsStyle::Dim},
               {"Win %",     PgListEnd[3], true, StatsStyle::Dim},
               {"Wagered",   PgListEnd[4], true, StatsStyle::Dim},
               {"Net",       PgListEnd[5], true, StatsStyle::Dim}});

    for (const auto kind : EPK::enumerators)
    {
        const auto o = bs.tallyProgressive(kind);
        auto row = blRow(EPK::displayName(kind), o.wins.count, o.losses.count,
                         o.wins.amountBet + o.losses.amountBet,
                         diff(o.wins.amount, o.losses.amount), 0, Distance{},
                         false);
        out.cells(fit(row));
    }
    const auto all = bs.tallyAllProgressive();
    auto total = blRow("All Progressive", all.wins.count, all.losses.count,
                       all.wins.amountBet + all.losses.amountBet,
                       diff(all.wins.amount, all.losses.amount), 0, Distance{},
                       true);
    out.cells(fit(total));

    // The bets that take a number
    constexpr ProgressiveKind Numbered[4] = {
        ProgressiveKind::PlaceRun,   ProgressiveKind::DontPlaceRun,
        ProgressiveKind::HardwayRun, ProgressiveKind::EasywayRun};

    out.blank().heading("By Number  (won-lost, net)");
    Row titles;
    Row heads{{"Num", 2, false, StatsStyle::Dim}};
    for (int g = 0; g < 4; ++g)
    {
        titles.push_back({EPK::displayName(Numbered[g]), PgNetEnd[g], true,
                          StatsStyle::Bold});
        heads.push_back({"W-L", PgWlEnd[g],  true, StatsStyle::Dim});
        heads.push_back({"Net", PgNetEnd[g], true, StatsStyle::Dim});
    }
    out.cells(titles);
    out.cells(heads);
    for (unsigned n : PointNumbers)
    {
        Row row{{std::to_string(n), 2, false, StatsStyle::Plain}};
        for (int g = 0; g < 4; ++g)
        {
            const bool valid = EPK::validNumber(Numbered[g], n);
            const auto o = valid ? bs.tallyProgressive(Numbered[g], n)
                                 : Craps::BetOutcomeStats{};
            const bool none = (o.wins.count + o.losses.count == 0);
            const long long net = diff(o.wins.amount, o.losses.amount);
            row.push_back({wonLost(o), PgWlEnd[g], true, StatsStyle::Plain});
            row.push_back({none ? std::string(F::Dash) : F::signedMoney(net),
                           PgNetEnd[g], true,
                           none ? StatsStyle::Dim : resultStyle(net)});
        }
        out.cells(row);
    }

    out.blank();
    for (const auto& line : F::wrap(
             std::string("Bets is the number decided. Wagered is the money put on "
             "them. A win pays the profit and a loss costs the wager. ") +
             (forTable
                 ? "Net is the result for the players, so a minus is money the "
                   "table kept. "
                 : "Net is this player's result. ") +
             "The other pages leave progressive bets out; the Bets page has "
             "them in one row.", 94))
        out.cells({{line, 2, false, StatsStyle::Dim}});
    return out;
}

} // namespace

//----------------------------------------------------------------

StatsLines
StatsReports::tableProgressive(const Ctrl::TableStatsSnapshot& snap, StatsView view)
{
    const bool session = (view == StatsView::Session);
    return progressiveLedger((session ? snap.session : snap.alltime).betStats,
                             session && snap.fromFile, true);
}

//----------------------------------------------------------------

StatsLines
StatsReports::playerProgressive(const Ctrl::PlayerStatsSnapshot& snap, StatsView view)
{
    const bool session = (view == StatsView::Session);
    return progressiveLedger((session ? snap.session : snap.alltime).betStats,
                             session && snap.fromFile, false);
}

//----------------------------------------------------------------

namespace {

// Bank and sessions.
constexpr int SsDurEnd     = 33;
constexpr int SsBetsEnd    = 41;
constexpr int SsIntakeEnd  = 52;
constexpr int SsPayoutEnd  = 63;
constexpr int SsBalanceEnd = 75;
constexpr int SsResultEnd  = 84;
constexpr int SsPlayersEnd = 93;
constexpr int SsHintEnd    = 95;
constexpr int SsMinRows    = 3;

// "2026-11-30T10:20:30", whatever the fraction of a second the date has.
std::string
shortDate(const Gen::Timepoint& when)
{
    return when.toString().substr(0, 19);
}

std::string
bankDate(Gen::Money amount, const Gen::Timepoint& when)
{
    return amount == 0 ? std::string(F::Dash) : shortDate(when);
}

// What the subject kept: intake less payout. Both banks work the same way.
// A table's bank takes in the bets it wins and pays out the bets it loses. A
// player's bank takes in what comes back from the table and pays out the
// bets placed.
long long
kept(Gen::Money intake, Gen::Money payout)
{
    return diff(intake, payout);
}

// What the result percent is a percent of: the table's intake, and the money
// a player put on bets, which is the player's payout.
Gen::Money
resultBase(Gen::Money intake, Gen::Money payout, bool ofTable)
{
    return ofTable ? intake : payout;
}

// "+$1,234  2026-11-30", or the dash when there is no such session.
std::string
netSessionText(bool valid, long long net, const Gen::Timepoint& date)
{
    if (!valid) return F::Dash;
    return F::signedMoney(net) + "  " + date.toString().substr(0, 10);
}

struct BankReportData
{
    const Craps::BankStats&      bank;
    const Craps::SessionHistory& hist;
    const Craps::BetStats&       bets;       // All-time, for the averages
    Gen::Money original;
    Gen::Money sessionStart;
    Gen::Money balance;
    bool session;
    bool fromFile;
    bool ofTable;
};

void
bankTop(StatsLines& out, const BankReportData& d)
{
    const Craps::BankStats& b = d.bank;

    out.heading("Bank");
    out.pairs("Starting bank",
              d.original == 0 ? std::string(F::Dash) : F::money(d.original),
              "Bank at session start", F::money(d.sessionStart));

    const long long change = d.session ? diff(d.balance, d.sessionStart)
                                       : diff(d.balance, d.original);
    const bool known = d.session || d.original != 0;
    out.pairs("Bank now", F::money(d.balance),
              d.session ? "Change this session" : "Change since install",
              known ? F::signedMoney(change) : std::string(F::Dash),
              StatsStyle::Plain, known ? resultStyle(change) : StatsStyle::Plain);

    out.pairs("Deposits",    F::countOrDash(b.numDeposits),
              "Amount deposited", F::moneyOrDash(b.amtDeposited));
    out.pairs("Withdrawals", F::countOrDash(b.numWithdrawals),
              "Amount withdrawn", F::moneyOrDash(b.amtWithdrawn));
    out.pairs("Refills",     F::countOrDash(b.numRefills),
              "Amount refilled", F::moneyOrDash(b.amtRefilled));
}

void
bankSessionView(StatsLines& out, const BankReportData& d)
{
    const Craps::BankStats& b = d.bank;
    const long long bal = kept(b.amtDeposited, b.amtWithdrawn);
    const Gen::Money base = resultBase(b.amtDeposited, b.amtWithdrawn, d.ofTable);
    const bool any = (b.amtDeposited != 0 || b.amtWithdrawn != 0);

    out.pairs(d.ofTable ? "Table kept" : "Player kept",
              any ? F::signedMoney(bal) : std::string(F::Dash),
              "Result %", F::signedPercent(bal, base),
              any ? resultStyle(bal) : StatsStyle::Plain,
              any ? resultStyle(bal) : StatsStyle::Plain);
    out.blank();
    out.note("The list of sessions and the averages are part of the "
             "All-Time statistics. Press Tab to see them.");
}

void
bankAlltimeTop(StatsLines& out, const BankReportData& d)
{
    const Craps::BankStats& b = d.bank;
    out.pairs("Most deposited in a session",
              F::moneyOrDash(b.maxAmtDepositedSession),
              "On", bankDate(b.maxAmtDepositedSession,
                             b.maxAmtDepositedSessionDate));
    out.pairs("Most withdrawn in a session",
              F::moneyOrDash(b.maxAmtWithdrawnSession),
              "On", bankDate(b.maxAmtWithdrawnSession,
                             b.maxAmtWithdrawnSessionDate));

    const Craps::SessionHistory& h = d.hist;
    const unsigned played = h.getNumSessionsAlltime();
    const long long bal = kept(b.amtDeposited, b.amtWithdrawn);
    const Gen::Money base = resultBase(b.amtDeposited, b.amtWithdrawn, d.ofTable);

    out.blank().heading("Sessions");
    out.pairs("Sessions played", F::countOrDash(played),
              "Longest session",
              played == 0 ? std::string(F::Dash)
                          : F::duration(h.getLongestSessionAlltime()));
    out.pairs("First session",
              played == 0 ? std::string(F::Dash)
                          : shortDate(h.getFirstSessionDate()),
              "Result % all sessions", F::signedPercent(bal, base),
              StatsStyle::Plain,
              base == 0 ? StatsStyle::Plain : resultStyle(bal));

    // The best session kept the most, which is the least payout over intake.
    const auto& best  = h.getWorstNetSession();
    const auto& worst = h.getBestNetSession();
    const long long bestNet  = -best.net;
    const long long worstNet = -worst.net;
    out.pairs("Best session",  netSessionText(best.valid,  bestNet,  best.date),
              "Worst session", netSessionText(worst.valid, worstNet, worst.date),
              best.valid  ? resultStyle(bestNet)  : StatsStyle::Plain,
              worst.valid ? resultStyle(worstNet) : StatsStyle::Plain);

    // Averages per session. The all-time statistics hold every session
    // that has ended, and the session count is the same count.
    const Craps::BetStats& bs = d.bets;
    out.pairs("Avg bets per session", F::ratio(bs.totNumBetsAllBets, played),
              "Avg wagered per session", F::average(bs.totAmtAllBets, played));
    out.pairs("Avg bets won per session", F::ratio(bs.totNumWinsAllBets, played),
              "Avg bets lost per session", F::ratio(bs.totNumLoseAllBets, played),
              StatsStyle::Win, StatsStyle::Lose);
    out.pairs("Avg intake per session", F::average(b.amtDeposited, played),
              "Avg payout per session", F::average(b.amtWithdrawn, played));
    out.pair ("Avg balance per session",
              played == 0 ? std::string(F::Dash)
                          : F::signedMoney(bal / static_cast<long long>(played)),
              played == 0 ? StatsStyle::Plain : resultStyle(bal));
}

void
bankHistory(StatsLines& out, const BankReportData& d, int scroll)
{
    const Craps::SessionHistory& h = d.hist;

    const std::string note = d.ofTable
        ? "Balance is what the table kept: intake less payout. Result % is "
          "balance over intake."
        : "Balance is what the player kept: intake, which is what came back, "
          "less payout, which is what was bet. Result % is balance over payout.";
    const auto noteLines = F::wrap(note, 94);

    // Newest first. As many sessions as the lines left will hold: the
    // blank, the heading, the column heads and the note take theirs.
    const auto& all = h.getSessions();
    const int total = static_cast<int>(all.size());
    const int used  = static_cast<int>(out.size()) + 3 +
                      static_cast<int>(noteLines.size());
    const int rows  = std::max(SsMinRows, StatsLayout::MaxLines - used);
    const int maxScroll = std::max(0, total - rows);
    scroll = std::clamp(scroll, 0, maxScroll);
    const int last = std::min(total, scroll + rows);

    std::string hint = "Newest first.";
    if (maxScroll > 0)
        hint = "Showing " + std::to_string(scroll + 1) + " to " +
               std::to_string(last) + " of " + std::to_string(total) +
               ", newest first. Up and Down scroll.";

    out.blank();
    out.cells({{"Session History", 2,         false, StatsStyle::Bold},
               {hint,              SsHintEnd, true,  StatsStyle::Dim}});
    out.cells({{"Date",     2,             false, StatsStyle::Dim},
               {"Duration", SsDurEnd,      true,  StatsStyle::Dim},
               {"Bets",     SsBetsEnd,     true,  StatsStyle::Dim},
               {"Intake",   SsIntakeEnd,   true,  StatsStyle::Dim},
               {"Payout",   SsPayoutEnd,   true,  StatsStyle::Dim},
               {"Balance",  SsBalanceEnd,  true,  StatsStyle::Dim},
               {"Result %", SsResultEnd,   true,  StatsStyle::Dim},
               {"Players",  SsPlayersEnd,  true,  StatsStyle::Dim}});

    for (int k = scroll; k < last; k++)
    {
        const auto& s = all[static_cast<std::size_t>(total - 1 - k)];
        const long long bal = kept(s.amtIntake, s.amtPayout);
        out.cells({{shortDate(s.date),                 2,            false, StatsStyle::Plain},
                   {F::duration(s.duration),       SsDurEnd,     true,  StatsStyle::Plain},
                   {F::countOrDash(s.numBets),     SsBetsEnd,    true,  StatsStyle::Plain},
                   {F::moneyOrDash(s.amtIntake),   SsIntakeEnd,  true,  StatsStyle::Plain},
                   {F::moneyOrDash(s.amtPayout),   SsPayoutEnd,  true,  StatsStyle::Plain},
                   {F::signedMoney(bal),           SsBalanceEnd, true,  resultStyle(bal)},
                   {F::signedPercent(bal, resultBase(s.amtIntake, s.amtPayout, d.ofTable)),
                    SsResultEnd, true, resultStyle(bal)},
                   {F::countOrDash(s.numPlayers),  SsPlayersEnd, true,  StatsStyle::Plain}});
    }
    if (total == 0)
        out.cells({{"No sessions have been saved yet.", 2, false, StatsStyle::Dim}});

    for (const auto& line : noteLines)
        out.cells({{line, 2, false, StatsStyle::Dim}});

    out.scrollRange(scroll, maxScroll);
}

StatsLines
bankReport(const BankReportData& d, int scroll)
{
    StatsLines out;
    if (d.session && d.fromFile)
        out.note(NotInPlay).blank();

    bankTop(out, d);
    if (d.session)
    {
        bankSessionView(out, d);
        return out;
    }
    bankAlltimeTop(out, d);
    bankHistory(out, d, scroll);
    return out;
}

} // namespace

//----------------------------------------------------------------

StatsLines
StatsReports::tableBank(const Ctrl::TableStatsSnapshot& snap, StatsView view,
                        int scroll)
{
    const bool session = (view == StatsView::Session);
    return bankReport({session ? snap.bankSession : snap.bankAlltime,
                       snap.alltime.sessionHistory, snap.alltime.betStats,
                       snap.originalStartBalance, snap.sessionStartBalance,
                       snap.balance, session, snap.fromFile, true}, scroll);
}

//----------------------------------------------------------------

StatsLines
StatsReports::playerBank(const Ctrl::PlayerStatsSnapshot& snap, StatsView view,
                         int scroll)
{
    const bool session = (view == StatsView::Session);
    return bankReport({session ? snap.bankSession : snap.bankAlltime,
                       snap.alltime.sessionHistory, snap.alltime.betStats,
                       snap.originalStartBalance, snap.sessionStartBalance,
                       snap.balance, session, snap.fromFile, false}, scroll);
}

//----------------------------------------------------------------

StatsLines
StatsReports::notBuilt(const std::string& pageName)
{
    StatsLines out;
    out.note("The " + pageName + " screen is not built yet.");
    return out;
}

//----------------------------------------------------------------

StatsLines
StatsReports::unavailable(const std::string& why)
{
    StatsLines out;
    out.note("These statistics could not be read.").blank().note(why);
    return out;
}

//----------------------------------------------------------------
