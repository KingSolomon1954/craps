//----------------------------------------------------------------
//
// File: ColorManager.cpp
//
//----------------------------------------------------------------

#include <cui/managers/ColorManager.h>
#include <controller/core/CrapsReaders.h>
#include <ncurses.h>
#include <gen/Logger.h>
#include <algorithm>
#include <cassert>
#include <vector>

using namespace Cui;

//----------------------------------------------------------------

ColorManager::ColorManager()
{
    initColorPairs();
    initPlayerColors();
}

//----------------------------------------------------------------

ColorManager&
ColorManager::instance()
{
    static ColorManager cm;
    return cm;
}

//----------------------------------------------------------------

void
ColorManager::initialize()
{
    initColorPairs();
    initPlayerColors();
}

//----------------------------------------------------------------

void
ColorManager::initColorPairs()
{
    init_pair(DefaultScreen,        COLOR_GREEN,   COLOR_BLACK);

    init_pair(PlayerColor1,         COLOR_WHITE,   -1);
    init_pair(PlayerColor2,         COLOR_MAGENTA, -1);
    init_pair(PlayerColor3,         COLOR_YELLOW,  -1);
    init_pair(PlayerColor4,         COLOR_BLUE,    -1);
    init_pair(PlayerColor5,         COLOR_RED,     -1);
    init_pair(PlayerColor6,         COLOR_CYAN,    -1);

    init_pair(SevenOut,             COLOR_RED,     -1);
    init_pair(PassLineWinner,       COLOR_YELLOW,  -1);
    init_pair(Point,                COLOR_MAGENTA, -1);
    init_pair(DialogMessageInfo,    COLOR_WHITE,   -1);
    init_pair(DialogMessageWarn,    COLOR_YELLOW,  -1);
    init_pair(DialogMessageError,   COLOR_RED,     -1);
    init_pair(DialogMessageCustom,  COLOR_MAGENTA, -1);

    init_pair(DialogErrorTitle,     COLOR_RED  ,   -1);
    init_pair(DialogErrorDesc,      COLOR_YELLOW,  -1);
    init_pair(DialogErrorCause,     COLOR_WHITE,   -1);
    init_pair(DialogErrorRepair,    COLOR_BLUE,    -1);
    init_pair(DialogErrorAddinfo,   COLOR_CYAN,    -1);
    init_pair(DialogErrorTrace,     COLOR_MAGENTA, -1);

    init_pair(MessageWin,           COLOR_GREEN,   -1);
    init_pair(MessageLose,          COLOR_RED,     -1);
    init_pair(MessageInfo,          COLOR_CYAN,    -1);
    init_pair(MessageHighlight,     COLOR_YELLOW,  -1);
    init_pair(MessageBrand,         COLOR_BLUE,    -1);

    bkgd(' ' | COLOR_PAIR(DefaultScreen));
}

//----------------------------------------------------------------

void
ColorManager::initPlayerColors()
{
    Gen::ErrorPass ep;
    Craps::TableId tableId;
    
    auto rc = Ctrl::CrapsReaders::getActiveCrapsTable(tableId, ep);
    if (rc == Gen::ReturnCode::Fail)
    {
        ep.prepend("ColorManager::initPlayerColors(1) unable to init; ");
        throw std::runtime_error(ep.description());
    }

    std::vector<Craps::PlayerId> ids;
    rc = Ctrl::CrapsReaders::readTablePlayers(tableId, ids, ep);
    if (rc == Gen::ReturnCode::Fail)
    {
        ep.prepend("ColorManager::initPlayerColors(2) unable to init; ");
        throw std::runtime_error(ep.description());
    }

    for (const auto& id : ids)
    {
        assignPlayerColor(id);
    }
}

//----------------------------------------------------------------

short
ColorManager::pair(PlayerColor color) const
{
    return PlayerColorPairs[static_cast<std::size_t>(color)];
}

//----------------------------------------------------------------

short
ColorManager::pair(Color color) const
{
    switch (color)
    {
        case Color::DefaultScreen:       return DefaultScreen;
        case Color::SevenOut:            return SevenOut;
        case Color::PassLineWinner:      return PassLineWinner;
        case Color::Point:               return Point;
        case Color::DialogMessageInfo:   return DialogMessageInfo;
        case Color::DialogMessageWarn:   return DialogMessageWarn;
        case Color::DialogMessageError:  return DialogMessageError;
        case Color::DialogMessageCustom: return DialogMessageCustom;
        case Color::DialogErrorTitle:    return DialogErrorTitle;
        case Color::DialogErrorDesc:     return DialogErrorDesc;
        case Color::DialogErrorCause:    return DialogErrorCause;
        case Color::DialogErrorRepair:   return DialogErrorRepair;
        case Color::DialogErrorAddinfo:  return DialogErrorAddinfo;
        case Color::DialogErrorTrace:    return DialogErrorTrace;
        case Color::MessageWin:          return MessageWin;
        case Color::MessageLose:         return MessageLose;
        case Color::MessageInfo:         return MessageInfo;
        case Color::MessageHighlight:    return MessageHighlight;
        case Color::MessageBrand:        return MessageBrand;
            
        default: assert(false && "Unhandled color");
    }

    return DefaultScreen;
}

//----------------------------------------------------------------
//
// Assign the next available player color.
//
// If the player already has a color, that color is returned.
// Returns std::nullopt if all player colors are currently assigned.
//
std::optional<PlayerColor>
ColorManager::assignPlayerColor(const Craps::PlayerId& playerId)
{
    // Already assigned?
    if (const auto color = getPlayerColor(playerId);
        color.has_value())
    {
        return color;
    }

    // Find the first available color slot.
    for (std::size_t i = 0; i < playerAssignments_.size(); ++i)
    {
        if (!playerAssignments_[i].has_value())
        {
            const auto color = static_cast<PlayerColor>(i);

            playerAssignments_[i] = PlayerColorAssignment{
                .playerId = playerId,
                .color = color
            };

            return color;
        }
    }

    // All six colors are currently assigned.
    return std::nullopt;
}

//----------------------------------------------------------------

std::optional<PlayerColor>
ColorManager::getPlayerColor(const Craps::PlayerId& playerId) const
{
    for (const auto& assignment : playerAssignments_)
    {
        if (assignment.has_value() &&
            assignment->playerId == playerId)
        {
            return assignment->color;
        }
    }

    return std::nullopt;
}

//----------------------------------------------------------------
//
// Release the player's color assignment.
//
void
ColorManager::releasePlayerColor(const Craps::PlayerId& playerId)
{
    for (auto& assignment : playerAssignments_)
    {
        if (assignment.has_value() &&
            assignment->playerId == playerId)
        {
            assignment.reset();
            return;
        }
    }
}

//----------------------------------------------------------------

void
ColorManager::clearPlayerColors()
{
    for (auto& assignment : playerAssignments_)
        assignment.reset();
}

//----------------------------------------------------------------

void
ColorManager::syncPlayerColors()
{
    Gen::ErrorPass ep;
    Craps::TableId tableId;
    std::vector<Craps::PlayerId> present;

    if (Ctrl::CrapsReaders::getActiveCrapsTable(tableId, ep) ==
            Gen::ReturnCode::Fail ||
        Ctrl::CrapsReaders::readTablePlayers(tableId, present, ep) ==
            Gen::ReturnCode::Fail)
    {
        LOG_ERROR("ColorManager::syncPlayerColors(): unable to read the "
                  "players at the table; " + ep.description());
        return;
    }

    for (auto& assignment : playerAssignments_)
    {
        if (assignment.has_value() &&
            std::find(present.begin(), present.end(),
                      assignment->playerId) == present.end())
        {
            assignment.reset();
        }
    }
    for (const auto& id : present)
    {
        (void) assignPlayerColor(id);   // Only six players fit anyway
    }
}

//----------------------------------------------------------------

void
ColorManager::onPlayerJonedTable(const Craps::PlayerId& playerId)
{
    auto pc = assignPlayerColor(playerId);
    assert(pc != std::nullopt);
}

//----------------------------------------------------------------

void
ColorManager::onPlayerLeftTable(const Craps::PlayerId& playerId)
{
    releasePlayerColor(playerId);
}

//----------------------------------------------------------------
