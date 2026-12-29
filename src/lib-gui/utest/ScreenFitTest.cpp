//----------------------------------------------------------------
//
// File: ScreenFitTest.cpp
//
//----------------------------------------------------------------

#include <gui/core/ScreenFit.h>
#include <doctest/doctest.h>

using Gui::ScreenFit;

namespace { constexpr sf::Vector2f design{1920.0f, 1080.0f}; }

//----------------------------------------------------------------

TEST_CASE("ScreenFit:fills a window of the same shape")
{
    const ScreenFit fit(design, {1280u, 720u});
    CHECK(fit.scale == doctest::Approx(2.0 / 3.0));
    CHECK(fit.view.getSize() == design);
    CHECK(fit.view.getViewport().size.x == doctest::Approx(1.0));
    CHECK(fit.view.getViewport().size.y == doctest::Approx(1.0));
}

//----------------------------------------------------------------

TEST_CASE("ScreenFit:other shapes get a border and are not stretched")
{
    const ScreenFit wide(design, {3840u, 1080u});
    CHECK(wide.scale == doctest::Approx(1.0));
    CHECK(wide.view.getViewport().position.x == doctest::Approx(0.25));
    CHECK(wide.view.getViewport().size.x     == doctest::Approx(0.5));
    CHECK(wide.view.getViewport().size.y     == doctest::Approx(1.0));

    const ScreenFit tall(design, {1920u, 2160u});
    CHECK(tall.scale == doctest::Approx(1.0));
    CHECK(tall.view.getViewport().position.y == doctest::Approx(0.25));
    CHECK(tall.view.getViewport().size.y     == doctest::Approx(0.5));
}

//----------------------------------------------------------------

TEST_CASE("ScreenFit:a window with no size is harmless")
{
    CHECK(ScreenFit(design, {0u, 0u}).scale == doctest::Approx(1.0));
}

//----------------------------------------------------------------
