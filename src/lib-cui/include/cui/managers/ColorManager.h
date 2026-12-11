//----------------------------------------------------------------
//
// File: ColorManager.h
//
//----------------------------------------------------------------

#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <craps/CrapsTypes.h>

namespace Cui
{

enum class Color
{
    DefaultScreen,
    SevenOut,
    PassLineWinner,
    Point,
    DialogMessageInfo,
    DialogMessageWarn,
    DialogMessageError,
    DialogMessageCustom,
    DialogErrorTitle,
    DialogErrorDesc,
    DialogErrorCause,
    DialogErrorRepair,
    DialogErrorAddinfo,
    DialogErrorTrace,
    MessageWin,
    MessageLose,
    MessageInfo,
    MessageHighlight,
    MessageBrand
};

enum class PlayerColor : std::size_t
{
    One = 0,
    Two,
    Three,
    Four,
    Five,
    Six
};


/// Manage colors
class ColorManager
{
public:
    ColorManager();
    static ColorManager& instance();

    ColorManager(const ColorManager&) = delete;
    ColorManager& operator=(const ColorManager&) = delete;

    // Must be called after ncurses start_color().
    void initialize();

    // Return the ncurses color-pair for a general CUI color.
    short pair(Color color) const;

    // Return the ncurses color-pair for a player color.
    short pair(PlayerColor color) const;

    // Return the player's currently assigned color, if any.
    std::optional<PlayerColor> getPlayerColor(
        const Craps::PlayerId& playerId) const;

    // Release all player color assignments.
    void clearPlayerColors();

    // Make the assignments match who is at the table now: release the
    // colors of players who left, give colors to players who joined.
    void syncPlayerColors();

    void onPlayerJonedTable(const Craps::PlayerId& playerId);
    void onPlayerLeftTable (const Craps::PlayerId& playerId);

    
private:
    static constexpr std::size_t MaxPlayerColors = 6;

    static constexpr short DefaultScreen       = 1;
    
    static constexpr short PlayerColor1        = 2;
    static constexpr short PlayerColor2        = 3;
    static constexpr short PlayerColor3        = 4;
    static constexpr short PlayerColor4        = 5;
    static constexpr short PlayerColor5        = 6;
    static constexpr short PlayerColor6        = 7;

    static constexpr short SevenOut            = 8;
    static constexpr short PassLineWinner      = 9;
    static constexpr short Point               = 10;
    static constexpr short DialogMessageInfo   = 11;
    static constexpr short DialogMessageWarn   = 12;
    static constexpr short DialogMessageError  = 13; 
    static constexpr short DialogMessageCustom = 14;
    static constexpr short DialogErrorTitle    = 15;
    static constexpr short DialogErrorDesc     = 16;
    static constexpr short DialogErrorCause    = 17;
    static constexpr short DialogErrorRepair   = 18;
    static constexpr short DialogErrorAddinfo  = 19;
    static constexpr short DialogErrorTrace    = 20;
    static constexpr short MessageWin          = 21;
    static constexpr short MessageLose         = 22;
    static constexpr short MessageInfo         = 23;
    static constexpr short MessageHighlight    = 24;
    static constexpr short MessageBrand        = 25;

    static constexpr std::array<short, MaxPlayerColors>
        PlayerColorPairs{
            PlayerColor1,
            PlayerColor2,
            PlayerColor3,
            PlayerColor4,
            PlayerColor5,
            PlayerColor6
        };

    struct PlayerColorAssignment
    {
        Craps::PlayerId playerId;
        PlayerColor color;
    };

    std::array<std::optional<PlayerColorAssignment>,
               MaxPlayerColors> playerAssignments_{};

private:
    void initColorPairs();
    void initPlayerColors();
    std::optional<PlayerColor> assignPlayerColor(
        const Craps::PlayerId& playerId);
    void releasePlayerColor(const Craps::PlayerId& playerId);
};

} // namespace Cui

//----------------------------------------------------------------
