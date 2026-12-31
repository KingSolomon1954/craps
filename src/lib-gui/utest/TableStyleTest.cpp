//----------------------------------------------------------------
//
// File: TableStyleTest.cpp
//
//----------------------------------------------------------------

#include <gui/style/TableStyle.h>
#include <doctest/doctest.h>

//----------------------------------------------------------------

TEST_CASE("TableStyle:a bet shows the largest chip that fits in it")
{
    const Gui::TableStyle style = Gui::TableStyle::royalBlue();
    CHECK(style.chipFor(1).value    == 1);
    CHECK(style.chipFor(4).value    == 1);
    CHECK(style.chipFor(5).value    == 5);
    CHECK(style.chipFor(24).value   == 5);
    CHECK(style.chipFor(25).value   == 25);
    CHECK(style.chipFor(99).value   == 25);
    CHECK(style.chipFor(100).value  == 100);
    CHECK(style.chipFor(5000).value == 100);
    CHECK(style.chipFor(0).value    == 1);
}

//----------------------------------------------------------------
