//----------------------------------------------------------------
//
// File: FontsTest.cpp
//
//----------------------------------------------------------------

#include <gui/style/Fonts.h>
#include <doctest/doctest.h>
#include <stdexcept>

//----------------------------------------------------------------

TEST_CASE("Fonts:a missing font is an error")
{
    CHECK_THROWS_AS(Gui::Fonts("/no/such/folder"), std::runtime_error);
}

//----------------------------------------------------------------
