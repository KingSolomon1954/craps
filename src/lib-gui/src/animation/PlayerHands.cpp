//----------------------------------------------------------------
//
// File: PlayerHands.cpp
//
//----------------------------------------------------------------

#include <gui/animation/PlayerHands.h>
#include <gui/model/ShownTable.h>
#include <algorithm>
#include <utility>

using namespace Gui;

namespace {

constexpr std::array<std::pair<ThrowStyle, const char*>, 6> styleWords
{{
    { ThrowStyle::WallSmacker, "Wall Smacker" },
    { ThrowStyle::FistShaker,  "Fist Shaker" },
    { ThrowStyle::HandSpread,  "Hand Spread" },
    { ThrowStyle::TwoFinger,   "Two Finger" },
    { ThrowStyle::Lob,         "High Lob" },
    { ThrowStyle::Backhand,    "Backhand" }
}};

constexpr std::array<std::pair<SkinTone, const char*>, 3> skinWords
{{
    { SkinTone::Light,  "Light" },
    { SkinTone::Medium, "Medium" },
    { SkinTone::Dark,   "Dark" }
}};

/// Players that come with the game
constexpr std::array<std::pair<std::string_view, ThrowStyle>, 6> known
{{
    { "550e8400-e29b-41d4-a716-446655440000", ThrowStyle::FistShaker },    // Nathan
    { "8f6c1fbc-bfc1-4e02-87bb-b71d5d2e87ff", ThrowStyle::HandSpread },    // Arthur
    { "50d2cd10-bef8-4c35-a0a4-5ff7d86944e1", ThrowStyle::TwoFinger },     // Paige
    { "e7fcde92-7a5a-4e8e-a565-5a42bcb40c14", ThrowStyle::WallSmacker },   // Lenny
    { "f3ecbc07-4c52-4d1b-a523-1bcd38b9fd4f", ThrowStyle::Lob },           // Winnifred
    { "48bdfa1a-2298-43ab-a837-f0f598d4563d", ThrowStyle::Backhand }       // YourMajesty
}};

//----------------------------------------------------------------

const char*
find(const auto& table, auto value)
{
    for (const auto& [key, words] : table) if (key == value) return words;
    return "";
}

//----------------------------------------------------------------

/// The value that the fewest looks have. Of several, the first from a place in the list that
/// depends on the player.
template<typename Value, std::size_t Size>
Value
rarest(const std::array<Value, Size>& values, const std::vector<HandLook>& looks,
       Value HandLook::* part, std::size_t from)
{
    Value       best  = values[from % Size];
    std::size_t least = looks.size() + 1;
    for (std::size_t i = 0; i < Size; ++i)
    {
        const Value value = values[(from + i) % Size];
        const auto  count = static_cast<std::size_t>(std::ranges::count(looks, value, part));
        if (count >= least) continue;
        best  = value;
        least = count;
    }
    return best;
}

} // namespace

//----------------------------------------------------------------

const char*
Gui::wordsFor(ThrowStyle style)
{
    return find(styleWords, style);
}

//----------------------------------------------------------------

const char*
Gui::wordsFor(SkinTone skin)
{
    return find(skinWords, skin);
}

//----------------------------------------------------------------

std::optional<ThrowStyle>
Gui::styleCalled(std::string_view words)
{
    for (const auto& [style, name] : styleWords) if (name == words) return style;
    return std::nullopt;
}

//----------------------------------------------------------------

std::optional<SkinTone>
Gui::skinCalled(std::string_view words)
{
    for (const auto& [skin, name] : skinWords) if (name == words) return skin;
    return std::nullopt;
}

//----------------------------------------------------------------
//
// First all those that have a hand or a style of their own, so that the others can take
// what is left.
//
void
PlayerHands::meet(const ShownTable& table)
{
    std::vector<HandLook>           looks;
    std::vector<const ShownPlayer*> others;
    const auto give = [&](const ShownPlayer& player, std::optional<ThrowStyle> style)
    {
        std::size_t from = 0;
        for (char c : player.id) from = from * 31 + static_cast<unsigned char>(c);
        const HandLook look
        {
            .style = style ? *style : rarest(throwStyles, looks, &HandLook::style, from),
            .skin  = rarest(skinTones, looks, &HandLook::skin, from)
        };
        looks_[player.id] = look;
        looks.push_back(look);
    };

    std::vector<std::pair<const ShownPlayer*, ThrowStyle>> delivered;
    for (const auto& player : table.seats)
    {
        if (!player) continue;
        const auto own = std::ranges::find(known, player->id, &decltype(known)::value_type::first);
        const auto it  = looks_.find(player->id);
        if (it != looks_.end())      looks.push_back(it->second);
        else if (own != known.end()) delivered.emplace_back(&*player, own->second);
        else                         others.push_back(&*player);
    }
    for (const auto& [player, style] : delivered) give(*player, style);
    for (const ShownPlayer* player : others)      give(*player, std::nullopt);
}

//----------------------------------------------------------------

HandLook
PlayerHands::lookOf(const std::string& player) const
{
    const auto it = looks_.find(player);
    return it == looks_.end() ? HandLook{} : it->second;
}

//----------------------------------------------------------------
