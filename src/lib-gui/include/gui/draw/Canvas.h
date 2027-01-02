//----------------------------------------------------------------
//
// File: Canvas.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/style/Fonts.h>
#include <gui/style/Gradient.h>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Vertex.hpp>
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace sf { class Texture; }  // fwd

namespace Gui {

enum class Align { Left, Center, Right };

/// How a piece of text looks. The size is in design units.
struct TextLook
{
    Face     face;
    float    size;
    Gradient color;
    Align    align = Align::Center;
};

/// Part of a row of text, with a color of its own
struct TextPiece
{
    std::string words;
    Gradient    color;
};

class Canvas
{
public:
    /// @name Lifecycle
    /// @{
    Canvas(sf::RenderTarget& target, const Fonts& fonts, float scale);
    /// @}

    /// @name Modifiers
    /// @{
    void box  (const sf::FloatRect& area, const Gradient& fill, float corner = 0.0f);
    void box  (const sf::FloatRect& area, const Glow& fill, float corner = 0.0f);
    void tint (const sf::FloatRect& area, sf::Color color);
    void frame(const sf::FloatRect& area, const Gradient& color, float width,
               float corner = 0.0f);
    void disc (sf::Vector2f center, float radius, const Gradient& fill);
    void line (const std::vector<sf::Vector2f>& points, float width, sf::Color color);
    void band (sf::Vector2f left, float leftHigh, sf::Vector2f right, float rightHigh,
               sf::Color color);
    void ring (sf::Vector2f center, float radius, const Gradient& color,
               float width);
    void dashes(sf::Vector2f center, float radius, const Gradient& color,
                float width, int count);
    void crown(sf::Vector2f center, float size, const Gradient& fill);
    void castle(sf::Vector2f center, float size, const Gradient& fill);
    void text (const std::string& words, sf::Vector2f baseline,
               const TextLook& look);
    void title(const std::string& words, sf::Vector2f baseline,
               const TextLook& look);
    void row  (const std::vector<TextPiece>& pieces, sf::Vector2f baseline,
               TextLook look, float width);
    std::size_t paragraph(const std::string& words, sf::Vector2f baseline,
                          const TextLook& look, float width, float lineHigh);
    void picture(const sf::Texture& picture, const sf::FloatRect& area, float corner = 0.0f);
    void mesh(const std::vector<sf::Vertex>& triangles);
    void clipped(const sf::FloatRect& area, const std::function<void(Canvas&)>& draw);
    void inside(sf::Vector2f origin, float scale,
                const std::function<void(Canvas&)>& draw);
    /// @}

    /// @name Observers
    /// @{
    float textWidth(const std::string& words, const TextLook& look) const;
    std::vector<std::string> lines(const std::string& words, const TextLook& look,
                                   float width) const;
    std::string cutToFit(const std::string& words, const TextLook& look,
                         float width) const;
    /// @}

private:
    using Shade = std::function<sf::Color(sf::Vector2f)>;

    sf::RenderTarget& target_;
    const Fonts&      fonts_;
    float             scale_;

    void fill(const sf::FloatRect& area, float corner, const Shade& shade,
              int rings);
    unsigned pixels(float size) const;
};

/*-----------------------------------------------------------*//**

@class Canvas

@brief Draws shaded shapes and lettering, in design units.

The target's view turns design units into pixels. The scale is pixels per
design unit. Letters are made at their size in pixels, so they are sharp
at every size of the window.

@li tint() adds a color to what is dark and hardly changes what is light, so
    light lettering stays as it was on a background of another color.
@li frame() and ring() draw a line of the given width, centered on the edge.
@li line() goes through the points, with its corners filled.
@li band() goes from one upright edge to another in a smooth bend. left and right are
    their top ends.
@li dashes() is a ring with gaps as long as its pieces.
@li text() takes UTF-8 and the point on the baseline that align refers to.
    The color goes from the top of the capitals to the baseline. No shader
    is needed: the letters are drawn as shaded shapes.
@li title() is centered text with a crown at each side.
@li row() is text in several colors, to the left or centered. It is made smaller when it is
    wider than the width. cutToFit() shortens words instead, with an
    ellipsis.
@li paragraph() is text in as many lines as lines() needs for the width, and returns how
    many.
@li picture() fills the area with it, with round corners.
@li mesh() draws triangles, each three corners with their colors.
@li clipped() lets the function draw, and shows only what is in the area.
@li inside() lets the function draw with the origin moved to a point, and larger
    or smaller by the scale.
@li crown() and castle() are as high as their size. The gate and the windows
    of the castle are open, so what is behind them shows.

It knows nothing about craps.

*/

} // namespace Gui

//----------------------------------------------------------------
