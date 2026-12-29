//----------------------------------------------------------------
//
// File: GradientTest.cpp
//
//----------------------------------------------------------------

#include <gui/style/Gradient.h>
#include <doctest/doctest.h>

using Gui::Glow;
using Gui::Gradient;

//----------------------------------------------------------------

TEST_CASE("Gradient:goes from top to middle to bottom")
{
    const sf::Color a{0, 0, 0}, b{100, 200, 50}, c{200, 0, 50};
    const Gradient g(a, b, c);
    CHECK(g.at(0.0f)  == a);
    CHECK(g.at(0.25f) == sf::Color{50, 100, 25});
    CHECK(g.at(0.5f)  == b);
    CHECK(g.at(1.0f)  == c);
    CHECK(g.at(-1.0f) == a);  // Beyond the ends the color stays
    CHECK(g.at(2.0f)  == c);
    CHECK(Gradient(a, c).at(0.5f) == sf::Color{100, 0, 25});
    CHECK(Gradient(b).at(0.7f) == b);
}

//----------------------------------------------------------------

TEST_CASE("Glow:darkens with the distance, after its start")
{
    const sf::Color in{200, 200, 200}, out{0, 0, 0};
    const Glow glow{{10.0f, 10.0f}, 100.0f, in, out, 0.5f};
    CHECK(glow.at({10.0f,  10.0f}) == in);
    CHECK(glow.at({60.0f,  10.0f}) == in);
    CHECK(glow.at({10.0f,  85.0f}) == sf::Color{100, 100, 100});
    CHECK(glow.at({10.0f, 500.0f}) == out);
}

//----------------------------------------------------------------
