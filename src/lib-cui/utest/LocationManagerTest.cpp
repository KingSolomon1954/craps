//----------------------------------------------------------------
//
// File: LocationManagerTest.cpp
//
//----------------------------------------------------------------

#include <cui/managers/LocationManager.h>
#include <cui/layouts/LayoutConsole.h>
#include <doctest/doctest.h>

using namespace Cui;

namespace {

LocationRequest
menuRequest(int rows, int cols)
{
    LocationRequest r;
    r.kind      = LocationKind::Menu;
    r.size.rows = rows;
    r.size.cols = cols;
    r.direction = Direction::Right;
    return r;
}

LocationRequest
fullScreenRequest()
{
    LocationRequest r;
    r.kind      = LocationKind::FullScreen;
    r.size.rows = LayoutConsole::height;
    r.size.cols = LayoutConsole::width;
    return r;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("LocationManager: a menu opened over a full screen fits inside it")
{
    LocationManager lm;
    REQUIRE(lm.findPosition(fullScreenRequest(), "", "ScreenStats"));

    const auto pos = lm.findPosition(menuRequest(9, 25), "ScreenStats",
                                     "MenuHelp");
    REQUIRE(pos.has_value());
    CHECK(pos->row >= 0);
    CHECK(pos->col >= 0);
    CHECK(pos->row + 9  <= LayoutConsole::height);
    CHECK(pos->col + 25 <= LayoutConsole::width);
}

//----------------------------------------------------------------

TEST_CASE("LocationManager: a menu still goes beside a smaller parent")
{
    LocationManager lm;
    LocationRequest parent = menuRequest(10, 25);
    const auto p = lm.findPosition(parent, "", "MenuControl");
    REQUIRE(p.has_value());

    const auto child = lm.findPosition(menuRequest(9, 25), "MenuControl",
                                       "MenuHelp");
    REQUIRE(child.has_value());
    CHECK(child->col == p->col + 25);   // directly to the right
    CHECK(child->row == p->row);
}

//----------------------------------------------------------------
