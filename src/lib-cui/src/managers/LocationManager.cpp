//----------------------------------------------------------------
//
// File: LocationManager.cpp
//
//----------------------------------------------------------------

#include <cui/managers/LocationManager.h>
#include <cui/layouts/LayoutConsole.h>
#include <gen/Logger.h>
#include <cassert>

using namespace Cui;

//----------------------------------------------------------------

LocationManager::LocationManager()
    : screenRows_(LayoutConsole::height),
      screenCols_(LayoutConsole::width)
{
}

/*-----------------------------------------------------------*//**

@brief Finds and reserves the best screen position for a surface.

The resulting position is registered under surfaceName so that
subsequent placement requests consider the new surface occupied.

@return std::nullopt if no suitable position is available, otherwise
        the position the surface should be placed at.

*/
std::optional<WindowPosition>
LocationManager::findPosition(const LocationRequest& request,
                              const std::string& parentName,
                              const std::string& surfaceName)
{
    assert(request.kind != LocationKind::Panel);      // Panels do not get moved
    assert(request.size.rows > 0 && request.size.cols > 0);
    
    std::optional<WindowPosition> position;

    if (request.kind == LocationKind::Dialog)
    {
        position = findDialogPosition(request);
    }
    else if (request.kind == LocationKind::Menu)
    {
        auto pr = getRect(parentName);
        if (!pr)
        {
            // Not in collection, so assume full screen parent
            position = WindowPosition{0, 0};
        }
        else
        {
            position = findMenuPosition(request, *pr);
            LOG_TRACE("findPosition() back from findMenuPosition");
        }
    }
    else if (request.kind == LocationKind::Independent)
    {
        position = findIndependentPosition(request);
    }
    else if (request.kind == LocationKind::FullScreen)
    {
        // Covers the whole terminal, and whatever else is on the stack
        // under it, so there is no overlap to avoid.
        position = WindowPosition{0, 0};
    }

    if (!position)
    {
        std::string s = "LocationManager::findPosition() returning std::nullopt. "
                        "Unable to find position for: " +
                        surfaceName + " parent: " + parentName;
        LOG_TRACE(s);
        assert(position);
        throw std::runtime_error(s);
    }

    // Add or replace existing rectangle location
    windows_[surfaceName] = {position->row,
                             position->col,
                             request.size.rows,
                             request.size.cols};
    return position;
}

//----------------------------------------------------------------

std::optional<WindowPosition>
LocationManager::findDialogPosition(const LocationRequest& request) const
{
    const int row = (screenRows_ - request.size.rows) / 2;
    const int col = (screenCols_ - request.size.cols) / 2;

    const WindowRect rect{
        row, col,
        request.size.rows,
        request.size.cols
    };

    if (fitsOnScreen(rect))
    {
        return WindowPosition{row, col};
    }

    return std::nullopt;
}

//----------------------------------------------------------------

std::optional<WindowPosition>
LocationManager::findMenuPosition(const LocationRequest& request,
                                  const WindowRect& parentRect) const
{
    // Preferred direction.
    if (request.direction == Direction::Right)
    {
        const WindowRect candidate{
            parentRect.row,
            parentRect.right() + 1,
            request.size.rows,
            request.size.cols
        };

        if (fitsOnScreen(candidate) && !overlapsExisting(candidate))
        {
            return WindowPosition{
                candidate.row,
                candidate.col
            };
        }
    }

    if (request.direction == Direction::Left)
    {
        const WindowRect candidate{
            parentRect.row,
            parentRect.col - request.size.cols,
            request.size.rows,
            request.size.cols
        };

        if (fitsOnScreen(candidate) && !overlapsExisting(candidate))
        {
            return WindowPosition{
                candidate.row,
                candidate.col
            };
        }
    }

    // Try the opposite horizontal direction.
    if (request.direction == Direction::Right)
    {
        const WindowRect candidate{
            parentRect.row,
            parentRect.col - request.size.cols,
            request.size.rows,
            request.size.cols
        };

        if (fitsOnScreen(candidate) && !overlapsExisting(candidate))
        {
            return WindowPosition{
                candidate.row,
                candidate.col
            };
        }
    }
    else
    {
        const WindowRect candidate{
            parentRect.row,
            parentRect.right() + 1,
            request.size.rows,
            request.size.cols
        };

        if (fitsOnScreen(candidate) && !overlapsExisting(candidate))
        {
            return WindowPosition{
                candidate.row,
                candidate.col
            };
        }
    }

    // No room beside the parent. This is the case when the parent is a
    // full screen, such as a statistics screen with the Help menu opened
    // over it. Overlay the menu inside the parent, against its right edge.
    // Anything else already on the stack under the new menu is hidden
    // while the menu is up, as with a dialog.
    {
        const WindowRect candidate{
            parentRect.row + 1,
            parentRect.right() - request.size.cols,
            request.size.rows,
            request.size.cols
        };

        if (fitsOnScreen(candidate))
        {
            return WindowPosition{candidate.row, candidate.col};
        }
    }

    return std::nullopt;
}

//----------------------------------------------------------------

std::optional<WindowPosition>
LocationManager::findIndependentPosition(const LocationRequest& request) const
{
    const int row = (screenRows_ - request.size.rows) / 2;
    const int col = (screenCols_ - request.size.cols) / 2;

    const WindowRect candidate{
        row,
        col,
        request.size.rows,
        request.size.cols
    };

    if (fitsOnScreen(candidate) && !overlapsExisting(candidate))
    {
        return WindowPosition{row, col};
    }

    return std::nullopt;
}

//----------------------------------------------------------------

bool
LocationManager::fitsOnScreen(const WindowRect& rect) const
{
    if (rect.row < 0 || rect.col < 0)
        return false;

    if (rect.rows <= 0 || rect.cols <= 0)
        return false;

    if (rect.bottom() >= screenRows_)
        return false;

    if (rect.right() >= screenCols_)
        return false;

    return true;
}

//----------------------------------------------------------------

bool
LocationManager::overlapsExisting(const WindowRect& rect) const
{
    for (const auto& [surfaceName, existing] : windows_)
    {
        const bool separated =
            rect.right()      < existing.col ||
            existing.right()  < rect.col     ||
            rect.bottom()     < existing.row ||
            existing.bottom() < rect.row;

        if (!separated) return true;
    }

    return false;
}

//----------------------------------------------------------------

std::optional<WindowRect>
LocationManager::getRect(const std::string& surfaceName) const
{
    const auto it = windows_.find(surfaceName);

    if (it == windows_.end()) return std::nullopt;
    return it->second;
}

//----------------------------------------------------------------

void
LocationManager::release(const std::string& surfaceName)
{
    windows_.erase(surfaceName);
}

//----------------------------------------------------------------
