//----------------------------------------------------------------
//
// File: GuiViewTest.cpp
//
//----------------------------------------------------------------

#include <gui/GuiView.h>
#include <doctest/doctest.h>
#include <cstdlib>
#include <stdexcept>

//----------------------------------------------------------------

TEST_CASE("GuiView:no display is an error, not a crash")
{
    unsetenv("DISPLAY");
    Gui::GuiView view;
    CHECK_THROWS_AS(view.start(), std::runtime_error);
    view.shutdown();  // Harmless when it never started
}

//----------------------------------------------------------------
