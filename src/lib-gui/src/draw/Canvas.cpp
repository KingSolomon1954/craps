//----------------------------------------------------------------
//
// File: Canvas.cpp
//
//----------------------------------------------------------------

#include <gui/draw/Canvas.h>
#include <SFML/Graphics/BlendMode.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Glyph.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/Graphics/View.hpp>
#include <SFML/System/String.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <sstream>
#include <vector>

using namespace Gui;

namespace {

using Points = std::vector<sf::Vector2f>;

//----------------------------------------------------------------
//
// Points around a rectangle with round corners. Long sides get points
// along the way, so that colors between them follow the shading. A corner gets
// as many points as show in that many pixels for a unit.
//
Points
outline(const sf::FloatRect& area, float corner, float pixels)
{
    constexpr float step = 40.0f;
    const float pi = std::numbers::pi_v<float>;

    const sf::Vector2f a = area.position;
    const sf::Vector2f b = area.position + area.size;
    const float        r = std::min({corner, area.size.x / 2.0f, area.size.y / 2.0f});

    const int          arcs = std::clamp(
        static_cast<int>(std::ceil(2.0f * std::sqrt(r * pixels))), 2, 10);

    // Middle of each corner's arc, clockwise from the top left
    const std::array<sf::Vector2f, 4> mid
    {{
        {a.x + r, a.y + r}, {b.x - r, a.y + r},
        {b.x - r, b.y - r}, {a.x + r, b.y - r}
    }};

    Points points;
    auto lineTo = [&](sf::Vector2f to)
    {
        if (!points.empty())
        {
            const sf::Vector2f from = points.back();
            // An even count puts a point in the middle, where Gradient bends
            const int n = 2 * std::max(1, static_cast<int>(
                std::ceil((to - from).length() / (2.0f * step))));
            for (int i = 1; i < n; ++i)
            {
                points.push_back(from + (to - from) *
                    (static_cast<float>(i) / static_cast<float>(n)));
            }
        }
        points.push_back(to);
    };

    for (std::size_t c = 0; c < mid.size(); ++c)
    {
        const float first = pi + static_cast<float>(c) * pi / 2.0f;
        const int   count = r > 0.0f ? arcs : 0;
        for (int i = 0; i <= count; ++i)
        {
            const float angle = first + (count == 0 ? 0.0f :
                static_cast<float>(i) / static_cast<float>(count) * pi / 2.0f);
            const sf::Vector2f p = mid[c] +
                sf::Vector2f{std::cos(angle), std::sin(angle)} * r;
            if (i == 0) lineTo(p); else points.push_back(p);
        }
    }
    lineTo(points.front());  // Closes it
    return points;
}

//----------------------------------------------------------------

sf::FloatRect
grow(const sf::FloatRect& area, float by)
{
    return {area.position - sf::Vector2f{by, by},
            area.size + sf::Vector2f{2.0f * by, 2.0f * by}};
}

//----------------------------------------------------------------

sf::FloatRect
around(sf::Vector2f center, float radius)
{
    return grow({center, {0.0f, 0.0f}}, radius);
}

} // namespace

//----------------------------------------------------------------

Canvas::Canvas(sf::RenderTarget& target, const Fonts& fonts, float scale)
    : target_(target)
    , fonts_(fonts)
    , scale_(scale)
{
}

//----------------------------------------------------------------
//
// Rings from the middle to the outline. The shade is right at every
// corner of every ring, and close enough between them.
//
void
Canvas::fill(const sf::FloatRect& area, float corner, const Shade& shade,
             int rings)
{
    const Points       edge   = outline(area, corner, scale_);
    const sf::Vector2f middle = area.getCenter();

    sf::VertexArray shape(sf::PrimitiveType::TriangleStrip);
    for (int ring = 0; ring < rings; ++ring)
    {
        const float in  = static_cast<float>(ring)     / static_cast<float>(rings);
        const float out = static_cast<float>(ring + 1) / static_cast<float>(rings);
        for (const sf::Vector2f& p : edge)
        {
            for (float part : {in, out})
            {
                const sf::Vector2f at = middle + (p - middle) * part;
                shape.append({at, shade(at)});
            }
        }
    }
    target_.draw(shape);
}

//----------------------------------------------------------------

void
Canvas::box(const sf::FloatRect& area, const Gradient& color, float corner)
{
    fill(area, corner, [&](sf::Vector2f p)
    {
        return color.at((p.y - area.position.y) / area.size.y);
    }, 1);  // Bends only at the middle, so one ring is exact
}

//----------------------------------------------------------------

void
Canvas::box(const sf::FloatRect& area, const Glow& color, float corner)
{
    fill(area, corner, [&](sf::Vector2f p) { return color.at(p); }, 12);
}

//----------------------------------------------------------------

void
Canvas::tint(const sf::FloatRect& area, sf::Color color)
{
    sf::RectangleShape shape(area.size);
    shape.setPosition(area.position);
    shape.setFillColor(color);
    target_.draw(shape, sf::BlendMode(sf::BlendMode::Factor::OneMinusDstColor,
                                      sf::BlendMode::Factor::One));
}

//----------------------------------------------------------------

void
Canvas::frame(const sf::FloatRect& area, const Gradient& color, float width,
              float corner)
{
    const float half = width / 2.0f;

    // Both edges come from one outline, so their points match up
    const Points       edge   = outline(area, corner, scale_);
    const sf::Vector2f middle = area.getCenter();
    const sf::Vector2f size   = area.size / 2.0f;
    const sf::FloatRect inner = grow(area, -std::min(corner, std::min(size.x, size.y)));
    const sf::Vector2f low    = inner.position;
    const sf::Vector2f high   = inner.position + inner.size;

    sf::VertexArray shape(sf::PrimitiveType::TriangleStrip);
    for (const sf::Vector2f& p : edge)
    {
        sf::Vector2f outward;
        if (corner > 0.0f)
        {
            const sf::Vector2f near{std::clamp(p.x, low.x, high.x),
                                    std::clamp(p.y, low.y, high.y)};
            outward = (p - near).normalized();
        }
        else  // Square corners go out in both directions
        {
            const sf::Vector2f d = p - middle;
            if (std::abs(d.x) >= size.x - 0.01f) outward.x = d.x < 0 ? -1.0f : 1.0f;
            if (std::abs(d.y) >= size.y - 0.01f) outward.y = d.y < 0 ? -1.0f : 1.0f;
        }
        const sf::Color shade = color.at((p.y - area.position.y) / area.size.y);
        shape.append({p - outward * half, shade});
        shape.append({p + outward * half, shade});
    }
    target_.draw(shape);
}

//----------------------------------------------------------------

void
Canvas::disc(sf::Vector2f center, float radius, const Gradient& color)
{
    box(around(center, radius), color, radius);
}

//----------------------------------------------------------------
//
// A strip with two points for each corner. A sharp corner is cut off, because
// its tip would be far away.
//
void
Canvas::line(const std::vector<sf::Vector2f>& points, float width, sf::Color color)
{
    constexpr float sharpest = 2.0f;
    std::vector<sf::Vector2f> path;
    for (const sf::Vector2f& point : points)
    {
        if (path.empty() || (point - path.back()).lengthSquared() > 0.0001f)
        {
            path.push_back(point);
        }
    }
    if (path.size() < 2) return;

    sf::VertexArray strip(sf::PrimitiveType::TriangleStrip);
    for (std::size_t i = 0; i < path.size(); ++i)
    {
        const std::size_t  from   = i == 0 ? 0 : i - 1;
        const std::size_t  to     = std::min(i + 1, path.size() - 1);
        const sf::Vector2f before = (path[std::max<std::size_t>(i, 1)] - path[from]).normalized();
        const sf::Vector2f after  = (path[to] - path[std::min(i, path.size() - 2)]).normalized();
        const sf::Vector2f sum    = before.perpendicular() + after.perpendicular();
        const bool         back   = sum.lengthSquared() < 0.0001f;
        const sf::Vector2f out    = back ? before.perpendicular() : sum.normalized();
        const float        reach  = std::min(
            sharpest, 1.0f / std::max(0.01f, std::abs(out.dot(before.perpendicular()))));
        strip.append({path[i] - out * (width / 2.0f * reach), color});
        strip.append({path[i] + out * (width / 2.0f * reach), color});
    }
    target_.draw(strip);
}

//----------------------------------------------------------------

void
Canvas::band(sf::Vector2f left, float leftHigh, sf::Vector2f right, float rightHigh,
             sf::Color color)
{
    constexpr int steps = 32;
    sf::VertexArray strip(sf::PrimitiveType::TriangleStrip);
    for (int i = 0; i <= steps; ++i)
    {
        const float part = static_cast<float>(i) / static_cast<float>(steps);
        const float bend = part * part * (3.0f - 2.0f * part);
        const float x    = left.x + (right.x - left.x) * part;
        const float y    = left.y + (right.y - left.y) * bend;
        strip.append({{x, y}, color});
        strip.append({{x, y + leftHigh + (rightHigh - leftHigh) * bend}, color});
    }
    target_.draw(strip);
}

//----------------------------------------------------------------

void
Canvas::ring(sf::Vector2f center, float radius, const Gradient& color, float width)
{
    frame(around(center, radius), color, width, radius);
}

//----------------------------------------------------------------

void
Canvas::dashes(sf::Vector2f center, float radius, const Gradient& color,
               float width, int count)
{
    constexpr int steps = 6;
    const float   turn  = std::numbers::pi_v<float> / static_cast<float>(count);
    const float   outer = radius + width / 2.0f;

    auto place = [&](float angle, float away)
    {
        const sf::Vector2f p{std::cos(angle) * away, std::sin(angle) * away};
        return sf::Vertex{center + p, color.at((p.y / outer + 1.0f) / 2.0f)};
    };
    for (int dash = 0; dash < count; ++dash)
    {
        sf::VertexArray piece(sf::PrimitiveType::TriangleStrip);
        for (int i = 0; i <= steps; ++i)
        {
            const float part  = static_cast<float>(i) / static_cast<float>(steps) - 0.5f;
            const float angle = (2.0f * static_cast<float>(dash) + part) * turn;
            piece.append(place(angle, radius - width / 2.0f));
            piece.append(place(angle, outer));
        }
        target_.draw(piece);
    }
}

//----------------------------------------------------------------
//
// Three points with a ball on each, on a band.
//
void
Canvas::crown(sf::Vector2f center, float size, const Gradient& color)
{
    auto place = [&](float x, float y)
    {
        return sf::Vertex{center + sf::Vector2f{x, y} * size, color.at(y + 0.5f)};
    };

    sf::VertexArray points(sf::PrimitiveType::Triangles);
    for (float side : {-1.0f, 1.0f})
    {
        points.append(place(side * 0.42f,  0.24f));
        points.append(place(side * 0.50f, -0.22f));
        points.append(place(0.0f,          0.24f));
    }
    points.append(place(-0.30f,  0.24f));
    points.append(place( 0.00f, -0.36f));
    points.append(place( 0.30f,  0.24f));
    target_.draw(points);

    sf::VertexArray band(sf::PrimitiveType::TriangleStrip);
    for (float x : {-0.42f, 0.42f})
    {
        band.append(place(x, 0.30f));
        band.append(place(x, 0.44f));
    }
    target_.draw(band);

    for (sf::Vector2f tip : {sf::Vector2f{-0.50f, -0.26f},
                             sf::Vector2f{ 0.00f, -0.42f},
                             sf::Vector2f{ 0.50f, -0.26f}})
    {
        disc(center + tip * size, 0.08f * size, color.at(tip.y + 0.5f));
    }
}

//----------------------------------------------------------------
//
// Two towers and a wall between them, all with battlements. The stones are
// placed around the gate and the windows.
//
void
Canvas::castle(sf::Vector2f center, float size, const Gradient& color)
{
    auto place = [&](float x, float y)
    {
        return sf::Vertex{center + sf::Vector2f{x, y} * size, color.at(y + 0.5f)};
    };
    sf::VertexArray stones(sf::PrimitiveType::Triangles);
    auto block = [&](float left, float top, float right, float bottom)
    {
        const sf::Vertex a = place(left, top),    b = place(right, top);
        const sf::Vertex c = place(left, bottom), d = place(right, bottom);
        for (const sf::Vertex& v : {a, b, c, c, b, d}) stones.append(v);
    };

    for (float middle : {-0.50f, 0.50f})  // The towers
    {
        for (float x : {-0.15f, 0.0f, 0.15f})
        {
            block(middle + x - 0.05f, -0.50f, middle + x + 0.05f, -0.36f);
        }
        block(middle - 0.20f, -0.36f, middle + 0.20f, -0.24f);
        block(middle - 0.16f, -0.24f, middle + 0.16f, -0.12f);
        block(middle - 0.16f, -0.12f, middle - 0.04f,  0.10f);  // Around the
        block(middle + 0.04f, -0.12f, middle + 0.16f,  0.10f);  // window
        block(middle - 0.16f,  0.10f, middle + 0.16f,  0.50f);
    }

    for (float x : {-0.21f, 0.0f, 0.21f})  // The wall
    {
        block(x - 0.06f, -0.16f, x + 0.06f, -0.04f);
    }
    block(-0.34f, -0.04f,  0.34f, 0.08f);
    block(-0.34f,  0.08f, -0.16f, 0.50f);
    block( 0.16f,  0.08f,  0.34f, 0.50f);

    constexpr int   steps  = 12;  // The round top of the gate
    constexpr float radius = 0.16f;
    auto arch = [](float x)
    {
        return 0.26f - std::sqrt(std::max(0.0f, radius * radius - x * x));
    };
    for (int i = 0; i < steps; ++i)
    {
        const float wide  = 2.0f * radius / static_cast<float>(steps);
        const float left  = -radius + static_cast<float>(i) * wide;
        const float right = left + wide;
        const sf::Vertex a = place(left, 0.08f),      b = place(right, 0.08f);
        const sf::Vertex c = place(left, arch(left)), d = place(right, arch(right));
        for (const sf::Vertex& v : {a, b, c, c, b, d}) stones.append(v);
    }
    target_.draw(stones);
}

//----------------------------------------------------------------

unsigned
Canvas::pixels(float size) const
{
    return static_cast<unsigned>(std::max(1L, std::lround(size * scale_)));
}

//----------------------------------------------------------------

float
Canvas::textWidth(const std::string& words, const TextLook& look) const
{
    const sf::Font& font = fonts_.get(look.face);
    const unsigned  size = pixels(look.size);
    float    width = 0.0f;
    char32_t last  = 0;
    for (char32_t c : sf::String::fromUtf8(words.begin(), words.end()))
    {
        width += font.getKerning(last, c, size) + font.getGlyph(c, size, false).advance;
        last = c;
    }
    return width / scale_;
}

//----------------------------------------------------------------
//
// Works in pixels from the start of the baseline. Each letter is cut where
// the shading starts, bends and ends, so the colors are exact.
//
void
Canvas::text(const std::string& words, sf::Vector2f baseline, const TextLook& look)
{
    const sf::Font& font = fonts_.get(look.face);
    const unsigned  size = pixels(look.size);
    const float     caps = font.getGlyph(U'H', size, false).bounds.size.y;

    if (look.align != Align::Left)
    {
        const float width = textWidth(words, look);
        baseline.x -= look.align == Align::Center ? width / 2.0f : width;
    }
    // Whole pixels, or the letters blur
    const sf::Vector2f origin{std::round(baseline.x * scale_),
                              std::round(baseline.y * scale_)};

    sf::VertexArray letters(sf::PrimitiveType::Triangles);
    float    x    = 0.0f;
    char32_t last = 0;
    for (char32_t c : sf::String::fromUtf8(words.begin(), words.end()))
    {
        x += font.getKerning(last, c, size);
        last = c;
        const sf::Glyph& glyph = font.getGlyph(c, size, false);

        if (glyph.textureRect.size.x == 0)  // A space
        {
            x += glyph.advance;
            continue;
        }

        // One pixel more on each side keeps the smooth edge
        const sf::FloatRect ink = grow(glyph.bounds, 1.0f);
        const sf::FloatRect tex = grow(sf::FloatRect(glyph.textureRect), 1.0f);
        const float left   = std::round(x) + ink.position.x;
        const float top    = ink.position.y;
        const float bottom = top + ink.size.y;

        auto corner = [&](float across, float y)
        {
            return sf::Vertex{
                (origin + sf::Vector2f{left + across, y}) / scale_,
                look.color.at((y + caps) / caps),
                tex.position + sf::Vector2f{across, y - top}};
        };

        float from = top;
        for (float to : {-caps, -caps / 2.0f, 0.0f, bottom})
        {
            to = std::min(to, bottom);
            if (to <= from) continue;
            const sf::Vertex a = corner(0.0f, from), b = corner(ink.size.x, from);
            const sf::Vertex d = corner(0.0f, to),   e = corner(ink.size.x, to);
            for (const sf::Vertex& v : {a, b, d, d, b, e}) letters.append(v);
            from = to;
        }
        x += glyph.advance;
    }

    // Asked for last, as adding a letter can replace the texture
    target_.draw(letters, &font.getTexture(size));
}

//----------------------------------------------------------------

void
Canvas::title(const std::string& words, sf::Vector2f baseline, const TextLook& look)
{
    TextLook centered = look;
    centered.align = Align::Center;
    text(words, baseline, centered);

    const float size = look.size * 0.95f;
    const float away = textWidth(words, look) / 2.0f + size * 1.2f;
    for (float side : {-1.0f, 1.0f})
    {
        crown({baseline.x + side * away, baseline.y - look.size * 0.36f},
              size, look.color);
    }
}

//----------------------------------------------------------------

void
Canvas::row(const std::vector<TextPiece>& pieces, sf::Vector2f baseline,
            TextLook look, float width)
{
    auto total = [&]
    {
        float sum = 0.0f;
        for (const TextPiece& piece : pieces) sum += textWidth(piece.words, look);
        return sum;
    };
    if (const float wide = total(); wide > width) look.size *= width / wide;

    float x = baseline.x - (look.align == Align::Center ? total() / 2.0f : 0.0f);
    look.align = Align::Left;
    for (const TextPiece& piece : pieces)
    {
        look.color = piece.color;
        text(piece.words, {x, baseline.y}, look);
        x += textWidth(piece.words, look);
    }
}

//----------------------------------------------------------------
//
// The origin goes on a whole pixel, or the letters blur.
//
std::vector<std::string>
Canvas::lines(const std::string& words, const TextLook& look, float width) const
{
    std::vector<std::string> all;
    std::istringstream       in(words);
    for (std::string word; in >> word;)
    {
        if (!all.empty() && textWidth(all.back() + " " + word, look) <= width)
        {
            all.back() += " " + word;
        }
        else all.push_back(word);
    }
    return all;
}

//----------------------------------------------------------------

std::size_t
Canvas::paragraph(const std::string& words, sf::Vector2f baseline, const TextLook& look,
                  float width, float lineHigh)
{
    const std::vector<std::string> all = lines(words, look, width);
    for (const std::string& line : all)
    {
        text(line, baseline, look);
        baseline.y += lineHigh;
    }
    return all.size();
}

//----------------------------------------------------------------

void
Canvas::picture(const sf::Texture& picture, const sf::FloatRect& area, float corner)
{
    const sf::Vector2f size(picture.getSize());
    const auto vertex = [&](sf::Vector2f point)
    {
        const sf::Vector2f part = (point - area.position).componentWiseDiv(area.size);
        return sf::Vertex{point, sf::Color::White, part.componentWiseMul(size)};
    };
    sf::VertexArray fan(sf::PrimitiveType::TriangleFan);
    fan.append(vertex(area.getCenter()));
    for (sf::Vector2f point : outline(area, corner, scale_)) fan.append(vertex(point));
    target_.draw(fan, &picture);
}

//----------------------------------------------------------------

void
Canvas::mesh(const std::vector<sf::Vertex>& triangles)
{
    if (triangles.empty()) return;
    target_.draw(triangles.data(), triangles.size(), sf::PrimitiveType::Triangles);
}

//----------------------------------------------------------------

void
Canvas::clipped(const sf::FloatRect& area, const std::function<void(Canvas&)>& draw)
{
    const sf::View     before = target_.getView();
    const sf::Vector2f all(target_.getSize());
    const sf::Vector2f low (target_.mapCoordsToPixel(area.position));
    const sf::Vector2f high(target_.mapCoordsToPixel(area.position + area.size));
    const auto part = [](float pixel, float most) { return std::clamp(pixel / most, 0.0f, 1.0f); };
    const sf::Vector2f from{part(low.x,  all.x), part(low.y,  all.y)};
    const sf::Vector2f to  {part(high.x, all.x), part(high.y, all.y)};
    sf::View cut = before;
    cut.setScissor({from, to - from});
    target_.setView(cut);
    draw(*this);
    target_.setView(before);
}

//----------------------------------------------------------------

void
Canvas::inside(sf::Vector2f origin, float scale, const std::function<void(Canvas&)>& draw)
{
    const sf::View     before = target_.getView();
    const sf::Vector2f start{std::round(origin.x * scale_) / scale_,
                             std::round(origin.y * scale_) / scale_};
    sf::View moved((before.getCenter() - start) / scale, before.getSize() / scale);
    moved.setViewport(before.getViewport());
    moved.setScissor(before.getScissor());
    target_.setView(moved);
    Canvas canvas(target_, fonts_, scale_ * scale);
    draw(canvas);
    target_.setView(before);
}

//----------------------------------------------------------------

std::string
Canvas::cutToFit(const std::string& words, const TextLook& look, float width) const
{
    if (textWidth(words, look) <= width) return words;

    // Whole letters, not bytes
    sf::String  shorter = sf::String::fromUtf8(words.begin(), words.end());
    std::string cut;
    do
    {
        if (shorter.isEmpty()) return "";
        do shorter.erase(shorter.getSize() - 1);
        while (!shorter.isEmpty() && shorter[shorter.getSize() - 1] == U' ');
        const auto utf8 = shorter.toUtf8();
        cut.assign(utf8.begin(), utf8.end());
        cut += "…";
    }
    while (textWidth(cut, look) > width);
    return cut;
}

//----------------------------------------------------------------
