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
static_assert(GridRows * GridCols == RollLog::Capacity);

// Chi-square limit for 10 degrees of freedom (11 totals) at 95%.
constexpr double ChiSquareLimit = 18.307;
constexpr std::size_t FewestRollsToJudge = 30;

std::string
rollText(const RollEntry& r)
{
    return std::to_string(r.d1 + r.d2) + "(" + std::to_string(r.d1) + "," +
           std::to_string(r.d2) + ")";
}

StatsStyle
rollStyle(const RollEntry& r)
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
StatsReports::rollHistory(const std::deque<RollEntry>& rolls,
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

    const std::size_t shown = std::min(rolls.size(), RollLog::Capacity);

    // Counts of each total, and when each was last seen.
    std::array<unsigned, 13> counts{};
    std::array<long, 13>     lastSeen;
    lastSeen.fill(-1);
    unsigned sevenOuts = 0, passWins = 0, points = 0;
    for (std::size_t i = 0; i < shown; i++)
    {
        const RollEntry& r = rolls[i];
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
