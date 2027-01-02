//----------------------------------------------------------------
//
// File: WindowStack.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/windows/FloatingWindow.h>
#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

namespace Gui {

class WindowStack
{
public:
    /// @name Lifecycle
    /// @{
    explicit WindowStack(std::vector<FloatingWindow> windows);
    /// @}

    /// @name Modifiers
    /// @{
    void toggle(std::size_t which);
    void open(std::size_t which, const std::string& title);   ///< In front
    void close(std::size_t which) { windows_[which].close(); }
    void closeFront();
    void put(std::size_t which, const WindowPlace& place) { windows_[which].put(place); }
    void setSmallest(float scale);
    std::optional<std::size_t> press(sf::Vector2f point);
    void drag(sf::Vector2f point);
    void release();
    /// @}

    /// @name Observers
    /// @{
    const FloatingWindow& at(std::size_t which) const { return windows_[which]; }
    std::optional<std::size_t> under(sf::Vector2f point) const;
    std::optional<std::size_t> front() const;
    bool isHeld() const;
    void draw(Canvas& canvas, const TableStyle& style, std::optional<sf::Vector2f> mouse,
              const std::function<void(Canvas&, std::size_t)>& contents) const;
    /// @}

private:
    std::vector<FloatingWindow> windows_;
    std::vector<std::size_t>    order_;   ///< From the back to the front

    void raise(std::size_t which);
    bool isCovered(std::size_t which) const;
};

/*-----------------------------------------------------------*//**

@class WindowStack

@brief The windows over the table, and which is in front of which.

A window is known by its place in the list given at the start. That never
changes, only the order in which they are drawn does.

@li A window comes to the front when it opens and when it is clicked.
@li toggle() closes an open window, but one that is behind another only comes to
    the front, because the user may not have seen it.
@li press() gives the window that took the click, and under() the one that
    would. Where windows overlap that is the one in front.
@li closeFront() closes only the one in front. front() is nothing when none is
    open.

*/

} // namespace Gui

//----------------------------------------------------------------
