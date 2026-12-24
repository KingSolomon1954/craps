//----------------------------------------------------------------
//
// File: DeepHistoryDialogsTest.cpp
//
// The text and layout rules of the Deep Roll and Deep Point History
// popups. The logs themselves are the table's: see RollRecorderTest.cpp
// in lib-craps.
//
//----------------------------------------------------------------

// doctest first: ncurses (via the dialog header) #defines timeout(),
// which clashes with doctest's timeout decorator.
#include <doctest/doctest.h>
#include <cui/dialogs/DialogDeepPointHistory.h>
#include <cui/dialogs/DialogDeepRollHistory.h>

using namespace Cui;
using Deep = DialogDeepRollHistory;

namespace {

Craps::RollRecord
rec(unsigned d1, unsigned d2)
{
    Craps::RollRecord r;
    r.d1 = d1;
    r.d2 = d2;
    return r;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("DialogDeepRollHistory: cell text is right justified")
{
    CHECK(Deep::cellText(rec(3, 4)) == " 7(3,4)");
    CHECK(Deep::cellText(rec(3, 4)).size() == 7);
    CHECK(Deep::cellText(rec(6, 5)) == "11(6,5)");
    CHECK(Deep::cellText(rec(1, 1)) == " 2(1,1)");
    CHECK(Deep::cellText(rec(6, 6)) == "12(6,6)");
    CHECK(Deep::cellText(rec(6, 4)) == "10(6,4)");
}

//----------------------------------------------------------------

TEST_CASE("DialogDeepRollHistory: grid reads down each column in turn")
{
    CHECK(Deep::indexAt(0, 0)  == 0);
    CHECK(Deep::indexAt(1, 0)  == 1);
    CHECK(Deep::indexAt(19, 0) == 19);
    CHECK(Deep::indexAt(0, 1)  == 20);
    CHECK(Deep::indexAt(19, 5) == 119);
}

//----------------------------------------------------------------

TEST_CASE("DialogDeepPointHistory: cell text")
{
    using D = DialogDeepPointHistory;
    CHECK(D::centered("4",  7) == "   4   ");
    CHECK(D::centered("10", 7) == "  10   ");
    CHECK(D::centered("12", 7).size() == 7);
    CHECK(D::centered("Winner", 3) == "Winner");   // Never cut

    Craps::PointRecord win{8, 1, true};
    Craps::PointRecord out{4, 8, false};
    CHECK(D::resultText(win) == "Winner");
    CHECK(D::resultText(out) == "7-out");
}

//----------------------------------------------------------------
