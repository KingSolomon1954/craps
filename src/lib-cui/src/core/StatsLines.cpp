//----------------------------------------------------------------
//
// File: StatsLines.cpp
//
//----------------------------------------------------------------

#include <cui/core/StatsLines.h>

using namespace Cui;

//----------------------------------------------------------------

StatsLines&
StatsLines::blank()
{
    lines_.push_back(StatsLine{});
    return *this;
}

//----------------------------------------------------------------

StatsLines&
StatsLines::heading(std::string text)
{
    StatsLine l;
    l.kind = StatsLine::Kind::Heading;
    l.text = std::move(text);
    lines_.push_back(std::move(l));
    return *this;
}

//----------------------------------------------------------------

StatsLines&
StatsLines::note(std::string text)
{
    StatsLine l;
    l.kind = StatsLine::Kind::Note;
    l.text = std::move(text);
    lines_.push_back(std::move(l));
    return *this;
}

//----------------------------------------------------------------

StatsLines&
StatsLines::pair(std::string label, std::string value, StatsStyle style)
{
    StatsLine l;
    l.kind = StatsLine::Kind::Pairs;
    l.left = {std::move(label), std::move(value), style};
    lines_.push_back(std::move(l));
    return *this;
}

//----------------------------------------------------------------

StatsLines&
StatsLines::pairs(std::string label1, std::string value1,
                  std::string label2, std::string value2,
                  StatsStyle style1, StatsStyle style2)
{
    StatsLine l;
    l.kind     = StatsLine::Kind::Pairs;
    l.left     = {std::move(label1), std::move(value1), style1};
    l.right    = {std::move(label2), std::move(value2), style2};
    l.hasRight = true;
    lines_.push_back(std::move(l));
    return *this;
}

//----------------------------------------------------------------

StatsLines&
StatsLines::cells(std::vector<StatsCell> cells)
{
    StatsLine l;
    l.kind  = StatsLine::Kind::Cells;
    l.cells = std::move(cells);
    lines_.push_back(std::move(l));
    return *this;
}

//----------------------------------------------------------------

StatsLines&
StatsLines::bars(StatsBar left)
{
    StatsLine l;
    l.kind    = StatsLine::Kind::Bars;
    l.leftBar = std::move(left);
    lines_.push_back(std::move(l));
    return *this;
}

//----------------------------------------------------------------

StatsLines&
StatsLines::bars(StatsBar left, StatsBar right)
{
    StatsLine l;
    l.kind        = StatsLine::Kind::Bars;
    l.leftBar     = std::move(left);
    l.rightBar    = std::move(right);
    l.hasRightBar = true;
    lines_.push_back(std::move(l));
    return *this;
}

//----------------------------------------------------------------

std::vector<StatsBar>
StatsLines::leftBars() const
{
    std::vector<StatsBar> v;
    for (const auto& l : lines_)
        if (l.kind == StatsLine::Kind::Bars) v.push_back(l.leftBar);
    return v;
}

//----------------------------------------------------------------

std::vector<StatsBar>
StatsLines::rightBars() const
{
    std::vector<StatsBar> v;
    for (const auto& l : lines_)
        if (l.kind == StatsLine::Kind::Bars && l.hasRightBar)
            v.push_back(l.rightBar);
    return v;
}

//----------------------------------------------------------------

std::vector<std::string>
StatsLines::row(const std::string& firstCell) const
{
    for (const auto& l : lines_)
    {
        if (l.kind == StatsLine::Kind::Cells && !l.cells.empty() &&
            l.cells[0].text == firstCell)
        {
            std::vector<std::string> v;
            for (const auto& c : l.cells) v.push_back(c.text);
            return v;
        }
    }
    return {};
}

//----------------------------------------------------------------

std::vector<std::vector<std::string>>
StatsLines::rows(const std::string& firstCell) const
{
    std::vector<std::vector<std::string>> all;
    for (const auto& l : lines_)
    {
        if (l.kind == StatsLine::Kind::Cells && !l.cells.empty() &&
            l.cells[0].text == firstCell)
        {
            std::vector<std::string> v;
            for (const auto& c : l.cells) v.push_back(c.text);
            all.push_back(std::move(v));
        }
    }
    return all;
}

//----------------------------------------------------------------

std::string
StatsLines::valueOf(const std::string& label) const
{
    for (const auto& l : lines_)
    {
        if (l.kind != StatsLine::Kind::Pairs) continue;
        if (l.left.label == label) return l.left.value;
        if (l.hasRight && l.right.label == label) return l.right.value;
    }
    return {};
}

//----------------------------------------------------------------
