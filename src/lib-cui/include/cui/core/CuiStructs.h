//----------------------------------------------------------------
//
// File: CuiStructs.h
//
//----------------------------------------------------------------

#pragma once

namespace Cui
{

static constexpr int MaxPlayers = 6;

/// Sizing a window
struct WindowSize
{
    int rows = 0;
    int cols = 0;
};

/// Window position
struct WindowPosition
{
    int row = 0;
    int col = 0;
};

/// Sizing a rectangle
struct WindowRect
{
    int row  = 0;
    int col  = 0;
    int rows = 0;
    int cols = 0;

    int bottom() const { return row + rows - 1; }
    int right()  const { return col + cols - 1; }
};

enum class Direction
{
    Right,
    Left,
    Below,
    Above
};

enum class LocationKind
{
    Menu,
    Dialog,
    Panel,
    FullScreen,
    Independent
};

/// Requesting a location to place a window
struct LocationRequest
{
    WindowSize size;
    LocationKind kind = LocationKind::Menu;
    Direction direction = Direction::Right;
};

//----------------------------------------------------------------

}  // namespace Cui
