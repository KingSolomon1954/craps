//----------------------------------------------------------------
//
// File: ProgressivePayouts.cpp
//
//----------------------------------------------------------------

#include <gui/table/ProgressivePayouts.h>
#include <gui/table/Words.h>
#include <craps/ProgressiveMessages.h>
#include <algorithm>
#include <ranges>

using namespace Gui;

namespace {

//----------------------------------------------------------------

bool
paysTheSame(const ShownLadder& a, const ShownLadder& b)
{
    return a.kind == b.kind && a.bonus == b.bonus &&
           std::ranges::equal(a.tiers, b.tiers, [](const auto& x, const auto& y)
           {
               return x.count == y.count && x.pays == y.pays;
           });
}

//----------------------------------------------------------------

std::string
nameOf(const std::vector<const ShownLadder*>& same)
{
    std::string name = progressiveName(same.front()->kind, same.front()->number);
    for (std::size_t i = 1; i < same.size(); ++i)
    {
        name += (i + 1 == same.size() ? " and " : ", ") + std::to_string(same[i]->number);
    }
    return name;
}

} // namespace

//----------------------------------------------------------------

std::vector<PayoutRow>
Gui::payoutRows(const ShownTable& table)
{
    std::vector<std::vector<const ShownLadder*>> groups;
    for (const ShownLadder& ladder : table.ladders)
    {
        if (ladder.tiers.empty()) continue;             // Not at this table
        const auto group = std::ranges::find_if(groups, [&](const auto& same)
        {
            return paysTheSame(*same.front(), ladder);
        });
        if (group == groups.end()) groups.push_back({&ladder});
        else                       group->push_back(&ladder);
    }

    std::vector<PayoutRow> rows;
    for (const auto& same : groups)
    {
        const ShownLadder& ladder = *same.front();
        PayoutRow row{nameOf(same), {}, ""};
        row.pays.resize(ladder.tiers.back().count);
        std::string now;
        for (const auto& [i, words] : std::views::enumerate(row.pays))
        {
            const auto tier = std::ranges::find(ladder.tiers, static_cast<unsigned>(i) + 1,
                                                &ShownLadder::Tier::count);
            if (tier != ladder.tiers.end())
            {
                now = Craps::ProgressiveMessages::oddsText(tier->pays);
            }
            words = now;                  // A count between two pays the lower one
        }
        if (ladder.bonus != 0)
        {
            row.bonus = Craps::ProgressiveMessages::oddsText(ladder.bonus);
        }
        rows.push_back(std::move(row));
    }
    return rows;
}

//----------------------------------------------------------------

void
Gui::drawPayouts(Canvas& canvas, const TableStyle& style, const ShownTable& table)
{
    constexpr float left   = 30.0f;
    constexpr float names  = 330.0f;   // Room for them
    constexpr float right  = 1418.0f;
    constexpr float top    = 84.0f;
    constexpr float bottom = 660.0f;

    const std::vector<PayoutRow> rows = payoutRows(table);
    std::size_t counts = 0;
    for (const PayoutRow& row : rows) counts = std::max(counts, row.pays.size());

    // A column for each count, and a wider one for the bonus
    const float wide = (right - left - names) / (static_cast<float>(counts) + 1.4f);
    const float high = std::min(30.0f, (bottom - top) / static_cast<float>(rows.size() + 1));
    const auto  middle = [&](std::size_t column)
    {
        return left + names + (static_cast<float>(column) + 0.5f) * wide;
    };
    const float bonus = right - 0.7f * wide;

    const TextLook head{Face::TextBold, 20.0f, style.gold};
    canvas.text("Count", {left, top}, {Face::TextBold, 20.0f, style.gold, Align::Left});
    for (std::size_t i = 0; i < counts; ++i)
    {
        canvas.text(std::to_string(i + 1), {middle(i), top}, head);
    }
    canvas.text("Royal bonus", {bonus, top}, head);

    const TextLook name{Face::Text, 19.0f, style.white, Align::Left};
    const TextLook pays{Face::Text, 19.0f, style.white};
    float y = top + 8.0f;
    for (const auto& [i, row] : std::views::enumerate(rows))
    {
        if (i % 2 == 0)
        {
            canvas.box({{left - 8.0f, y}, {right - left + 16.0f, high}}, style.countBox, 4.0f);
        }
        const float baseline = y + high / 2.0f + 7.0f;
        canvas.text(row.name, {left, baseline}, name);
        for (std::size_t count = 0; count < row.pays.size(); ++count)
        {
            const bool none = row.pays[count].empty();
            canvas.text(none ? "-" : row.pays[count], {middle(count), baseline},
                        {Face::Text, 19.0f, none ? style.off : style.white});
        }
        canvas.text(row.bonus, {bonus, baseline}, pays);
        y += high;
    }

    const TextLook note{Face::Text, 18.0f, style.white, Align::Left};
    canvas.text("All pay to 1, in whole dollars, and the wager comes back too. At 4.7, a $10 "
                "wager wins $47.", {left, 696.0f}, note);
    canvas.text("A bet pays for the highest count it reached, when it is over. A dash pays "
                "nothing.", {left, 722.0f}, note);
}

//----------------------------------------------------------------

sf::FloatRect
Gui::payoutsButton()
{
    return {{1254.0f, 684.0f}, {164.0f, 42.0f}};
}

//----------------------------------------------------------------

void
Gui::drawPayoutsButton(Canvas& canvas, const TableStyle& style, bool onPayouts, bool lit)
{
    const sf::FloatRect area = payoutsButton();
    canvas.box(area, lit ? style.hot : style.betBox, 10.0f);
    canvas.frame(area, style.gold, 2.5f, 10.0f);
    canvas.text(onPayouts ? "Bets (p)" : "Payouts (p)",
                area.getCenter() + sf::Vector2f{0.0f, 7.0f},
                {Face::TextBold, 20.0f, style.white});
}

//----------------------------------------------------------------
