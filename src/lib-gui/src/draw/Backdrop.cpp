//----------------------------------------------------------------
//
// File: Backdrop.cpp
//
//----------------------------------------------------------------

#include <gui/draw/Backdrop.h>
#include <SFML/Graphics/Sprite.hpp>
#include <algorithm>

using namespace Gui;

//----------------------------------------------------------------

sf::ContextSettings
Backdrop::smoothEdges()
{
    sf::ContextSettings settings;
    settings.antiAliasingLevel =
        std::min(4u, sf::RenderTexture::getMaximumAntiAliasingLevel());
    return settings;
}

//----------------------------------------------------------------

void
Backdrop::draw(sf::RenderTarget& target,
               const std::function<void(sf::RenderTarget&)>& paint)
{
    const sf::Vector2u size = target.getSize();
    if (size != size_)
    {
        size_ = {};
        if (!picture_.resize(size, smoothEdges()))
        {
            paint(target);
            return;
        }
        paint(picture_);
        picture_.display();
        size_ = size;
    }

    // One pixel of the picture on each pixel of the target
    const sf::View before = target.getView();
    target.setView(sf::View(sf::FloatRect({0.0f, 0.0f}, sf::Vector2f(size))));
    target.draw(sf::Sprite(picture_.getTexture()));
    target.setView(before);
}

//----------------------------------------------------------------
