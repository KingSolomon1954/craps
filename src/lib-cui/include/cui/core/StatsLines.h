//----------------------------------------------------------------
//
// File: StatsLines.h
//
//----------------------------------------------------------------
#pragma once

#include <string>
#include <vector>

namespace Cui {

/// How a value is drawn.
enum class StatsStyle
{
    Plain, Bold, Win, Lose, Dim, Highlight,
    RollSevenOut, RollPassWin, RollPoint   ///< The roll history's colors
};

/// One "label ...... value" pair.
struct StatsPair
{
    std::string label;
    std::string value;
    StatsStyle  style = StatsStyle::Plain;   ///< Of the value
};

/// Text at a column. For a table row or a column head.
struct StatsCell
{
    std::string text;
    int         col        = 0;       ///< First column, or last if alignRight
    bool        alignRight = false;
    StatsStyle  style      = StatsStyle::Plain;
};

/// One row of a bar graph.
struct StatsBar
{
    std::string label;        ///< The number
    std::string count;
    std::string share;        ///< Percent of all
    std::string expected;     ///< Percent expected
    double      fraction = 0; ///< Length of the bar, 0 to 1
};

/// Where things go on a statistics screen, in columns from the left edge.
namespace StatsLayout {
constexpr int PairLeftCol  = 2;      ///< A pair on the left of a line
constexpr int PairRightCol = 52;     ///< A pair on the right
constexpr int PairWidth    = 44;
constexpr int MaxLines     = 30;     ///< Lines that fit in the body

constexpr int GraphLeftCol  = 2;     ///< Origin of a graph on the left
constexpr int GraphRightCol = 50;    ///< Origin of a graph on the right
constexpr int GraphBarOff   = 4;     ///< Column of the bar, from the origin
constexpr int GraphBarWidth = 20;
constexpr int GraphCountEnd = 31;    ///< Last column of the count
constexpr int GraphShareEnd = 38;
constexpr int GraphExpEnd   = 45;

} // namespace StatsLayout

/// @brief One line of a statistics screen
///
/// A blank, a heading, a note, one or two pairs side by side, cells at
/// columns, or one or two bars side by side.
struct StatsLine
{
    enum class Kind { Blank, Heading, Note, Pairs, Cells, Bars };

    Kind        kind = Kind::Blank;
    std::string text;               ///< Heading or note
    StatsPair   left;
    StatsPair   right;
    bool        hasRight = false;

    std::vector<StatsCell> cells;   ///< For Cells
    StatsBar    leftBar;            ///< For Bars
    StatsBar    rightBar;
    bool        hasRightBar = false;
};

/*-----------------------------------------------------------*//**

@class StatsLines

@brief The content of one statistics screen, as lines.

Built by the functions in StatsReports and drawn by ScreenStats. It has no
ncurses, so the numbers on a screen can be tested.

*/
class StatsLines
{
public:
    StatsLines& blank();
    StatsLines& heading(std::string text);
    StatsLines& note(std::string text);
    StatsLines& pair(std::string label, std::string value,
                     StatsStyle style = StatsStyle::Plain);
    /// Two pairs on one line.
    StatsLines& pairs(std::string label1, std::string value1,
                      std::string label2, std::string value2,
                      StatsStyle style1 = StatsStyle::Plain,
                      StatsStyle style2 = StatsStyle::Plain);

    /// A row of cells, each at its own column.
    StatsLines& cells(std::vector<StatsCell> cells);
    /// One bar graph row, or two side by side.
    StatsLines& bars(StatsBar left);
    StatsLines& bars(StatsBar left, StatsBar right);

    /// For a screen with more rows than fit: the first row shown and the
    /// last first row there can be. Both 0 when nothing scrolls.
    StatsLines& scrollRange(int pos, int max) { scrollPos_ = pos; scrollMax_ = max; return *this; }
    int scrollPos() const { return scrollPos_; }
    int scrollMax() const { return scrollMax_; }

    const std::vector<StatsLine>& lines() const { return lines_; }
    std::size_t size()                    const { return lines_.size(); }

    /// The value of the first pair with this label, left or right; empty
    /// if there is none. For tests.
    std::string valueOf(const std::string& label) const;

    /// The bar rows, left graph first then right graph, in order. For tests.
    std::vector<StatsBar> leftBars()  const;
    std::vector<StatsBar> rightBars() const;

    /// The cell texts of the first Cells row whose first cell has this
    /// text. Empty if none. For tests.
    std::vector<std::string> row(const std::string& firstCell) const;

    /// Every Cells row whose first cell has this text, in order. For tests.
    std::vector<std::vector<std::string>> rows(const std::string& firstCell) const;

private:
    std::vector<StatsLine> lines_;
    int scrollPos_ = 0;
    int scrollMax_ = 0;
};

} // namespace Cui

//----------------------------------------------------------------
