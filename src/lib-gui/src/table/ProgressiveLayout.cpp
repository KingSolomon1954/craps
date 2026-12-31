//----------------------------------------------------------------
//
// File: ProgressiveLayout.cpp
//
//----------------------------------------------------------------

#include <gui/table/ProgressiveLayout.h>
#include <algorithm>
#include <array>

using namespace Gui;
using Craps::ProgressiveKind;

namespace {

constexpr float usualWidth = 50.0f;

struct Place
{
    ProgressiveKind kind;
    sf::Vector2f    corner;      ///< Of its first box
    float           widest;      ///< Room for the boxes
};

constexpr float left   = 24.0f;
constexpr float right  = 874.0f;
constexpr float top    = 73.0f;
constexpr float apart  = 67.0f;
constexpr float grids  = 424.0f;

constexpr std::array<Place, 13> places
{{
    { ProgressiveKind::PassLineRun,    {left,  top},                 800.0f },
    { ProgressiveKind::DontPassRun,    {left,  top + 1.0f * apart},  800.0f },
    { ProgressiveKind::CrapsRun,       {left,  top + 2.0f * apart},  800.0f },
    { ProgressiveKind::NaturalRun,     {left,  top + 3.0f * apart},  800.0f },
    { ProgressiveKind::FieldRun,       {left,  top + 4.0f * apart},  800.0f },
    { ProgressiveKind::PointRatchet,   {right, top},                 550.0f },
    { ProgressiveKind::EdgeRatchet,    {right, top + 1.0f * apart},  550.0f },
    { ProgressiveKind::RainbowRatchet, {right, top + 2.0f * apart},  550.0f },
    { ProgressiveKind::DontFieldRun,   {right, top + 4.0f * apart},  550.0f },
    { ProgressiveKind::PlaceRun,       {  54.0f, grids},             250.0f },
    { ProgressiveKind::DontPlaceRun,   { 358.0f, grids},             500.0f },
    { ProgressiveKind::HardwayRun,     { 912.0f, grids},             200.0f },
    { ProgressiveKind::EasywayRun,     {1166.0f, grids},             250.0f }
}};

} // namespace

//----------------------------------------------------------------

sf::FloatRect
ProgressiveRow::box(unsigned count) const
{
    return {{corner.x + static_cast<float>(count) * boxWide, corner.y},
            {boxWide, ProgressiveLayout::boxHigh}};
}

//----------------------------------------------------------------

sf::Vector2f
ProgressiveRow::marker(unsigned count, std::size_t seat) const
{
    const float across = static_cast<float>(seat % 3) - 1.0f;
    const float down   = seat < 3 ? -1.0f : 1.0f;
    return box(count).getCenter() + sf::Vector2f{across * 0.3f * boxWide, down * 8.5f};
}

//----------------------------------------------------------------

ProgressiveLayout::ProgressiveLayout(const ShownTable& table)
    : table_(table)
{
    for (const Place& place : places)
    {
        sf::Vector2f corner = place.corner;
        for (const ShownLadder& ladder : table.ladders)
        {
            if (ladder.kind != place.kind || ladder.tiers.empty()) continue;
            const float boxes = static_cast<float>(ladder.tiers.back().count + 1);
            rows_.push_back({&ladder, corner, std::min(usualWidth, place.widest / boxes),
                             ladder.number != 0, corner == place.corner});
            corner.y += boxHigh;
        }
    }
}

//----------------------------------------------------------------

std::optional<ProgressiveLayout::Box>
ProgressiveLayout::boxAt(sf::Vector2f point) const
{
    for (const ProgressiveRow& row : rows_)
    {
        for (unsigned count = 0; count <= row.ladder->tiers.back().count; ++count)
        {
            if (row.box(count).contains(point)) return Box{&row, count};
        }
    }
    return std::nullopt;
}

//----------------------------------------------------------------

std::vector<ProgressiveLayout::Marker>
ProgressiveLayout::markers() const
{
    std::vector<Marker> all;
    for (std::size_t seat = 0; seat < table_.seats.size(); ++seat)
    {
        if (!table_.seats[seat]) continue;
        for (const ShownProgressive& bet : table_.seats[seat]->progressives)
        {
            if (!table_.shows(seat, {BetName::Invalid, bet.number, bet.kind})) continue;
            const auto row = std::ranges::find_if(rows_, [&](const ProgressiveRow& r)
            {
                return r.ladder->kind == bet.kind && r.ladder->number == bet.number;
            });
            if (row != rows_.end()) all.push_back({seat, &bet, &*row});
        }
    }
    return all;
}

//----------------------------------------------------------------
//
// The nearest one, with a little room around it.
//
std::optional<ProgressiveLayout::Marker>
ProgressiveLayout::markerAt(sf::Vector2f point) const
{
    std::optional<Marker> best;
    float nearest = markerRadius + 1.5f;
    for (const Marker& marker : markers())
    {
        const float away = (marker.row->marker(marker.bet->count, marker.seat) -
                            point).length();
        if (away > nearest) continue;
        nearest = away;
        best    = marker;
    }
    return best;
}

//----------------------------------------------------------------
