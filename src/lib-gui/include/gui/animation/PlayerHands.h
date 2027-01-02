//----------------------------------------------------------------
//
// File: PlayerHands.h
//
//----------------------------------------------------------------

#pragma once

#include <array>
#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace Gui {

struct ShownTable;  // fwd

/// The ways to throw
enum class ThrowStyle
{
    WallSmacker,    ///< Cocked back, then straight and hard at the wall
    FistShaker,     ///< Shaken in the fist, then low with a good bounce
    HandSpread,     ///< All the fingers open, and the dice part as they fly
    TwoFinger,      ///< A flick of the wrist with little spin
    Lob,            ///< From the open palm, high and slow
    Backhand        ///< Across the body, spinning sideways
};

enum class SkinTone { Light, Medium, Dark };

/// What a player's throwing hand is like
struct HandLook
{
    ThrowStyle style = ThrowStyle::FistShaker;
    SkinTone   skin  = SkinTone::Medium;

    bool operator==(const HandLook&) const = default;
};

constexpr std::array<ThrowStyle, 6> throwStyles
{
    ThrowStyle::WallSmacker, ThrowStyle::FistShaker, ThrowStyle::HandSpread,
    ThrowStyle::TwoFinger,   ThrowStyle::Lob,        ThrowStyle::Backhand
};
constexpr std::array<SkinTone, 3> skinTones{SkinTone::Light, SkinTone::Medium, SkinTone::Dark};

const char* wordsFor(ThrowStyle style);          ///< "Wall Smacker"
const char* wordsFor(SkinTone skin);             ///< "Light"
std::optional<ThrowStyle> styleCalled(std::string_view words);
std::optional<SkinTone>   skinCalled(std::string_view words);

class PlayerHands
{
public:
    using Looks = std::map<std::string, HandLook>;      ///< By the player's id

    /// @name Modifiers
    /// @{
    void recall(const Looks& looks) { looks_ = looks; }
    void meet(const ShownTable& table);                 ///< New players get a hand
    void set(const std::string& player, HandLook look) { looks_[player] = look; }
    /// @}

    /// @name Observers
    /// @{
    HandLook lookOf(const std::string& player) const;
    const Looks& all() const { return looks_; }
    /// @}

private:
    Looks looks_;
};

/*-----------------------------------------------------------*//**

@class PlayerHands

@brief Which style and skin tone each player throws the dice with.

A hand belongs to the player and not to the seat. Once given it stays the same, at any seat
and any table, and GuiMemory keeps it for the next game.

@li The players that come with the game have a style that suits them: Lenny, who throws the
    dice hard, is the wall smacker.
@li Any other player gets the style that the fewest at the table have, so that six players
    have six styles.
@li set() is for the user, who can choose.

*/

} // namespace Gui

//----------------------------------------------------------------
