//----------------------------------------------------------------
//
// File: Backdrop.h
//
//----------------------------------------------------------------

#pragma once

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/RenderTexture.hpp>
#include <functional>

namespace Gui {

class Backdrop
{
public:
    /// @name Modifiers
    /// @{
    void draw(sf::RenderTarget& target,
              const std::function<void(sf::RenderTarget&)>& paint);
    void expire() { size_ = {}; }  ///< Something in the picture changed
    /// @}

    /// Asked for when a window or picture is made, for smooth edges.
    static sf::ContextSettings smoothEdges();

private:
    sf::RenderTexture picture_;
    sf::Vector2u      size_;     ///< Of the picture, none before the first
};

/*-----------------------------------------------------------*//**

@class Backdrop

@brief Keeps a picture of what does not change from frame to frame.

draw() copies the picture to the target. It calls paint to make the picture
first, but only when the target has another size than last time, or after
expire(). The target's view is left as it was.

When the computer cannot make the picture, paint draws in the target every
time, which is slower and looks the same.

*/

} // namespace Gui

//----------------------------------------------------------------
