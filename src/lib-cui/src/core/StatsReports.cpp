//----------------------------------------------------------------
//
// File: StatsReports.cpp
//
//----------------------------------------------------------------

#include <cui/core/StatsReports.h>
#include <cui/core/StatsFormat.h>
#include <craps/BetStats.h>
#include <craps/RollStats.h>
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
