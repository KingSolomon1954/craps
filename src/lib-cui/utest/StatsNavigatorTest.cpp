//----------------------------------------------------------------
//
// File: StatsNavigatorTest.cpp
//
//----------------------------------------------------------------

#include <doctest/doctest.h>
#include <cui/core/StatsNavigator.h>

using namespace Cui;

namespace {

std::vector<StatsSubject>
subjects(std::size_t n)
{
    std::vector<StatsSubject> v;
    for (std::size_t i = 0; i < n; i++)
    {
        StatsSubject s;
        s.id   = "id" + std::to_string(i);
        s.name = "Name" + std::to_string(i);
        v.push_back(s);
    }
    return v;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("StatsNavigator opens at the chosen subject and first page")
{
    StatsNavigator nav;
    nav.open(StatsKind::Player, subjects(4), 2);

    CHECK(nav.kind() == StatsKind::Player);
    CHECK(nav.subjectIndex() == 2);
    CHECK(nav.subject().id == "id2");
    CHECK(nav.numSubjects() == 4);
    CHECK(nav.pageIndex() == 0);
    CHECK(nav.view() == StatsView::Session);
}

TEST_CASE("StatsNavigator open with an index out of range uses the first")
{
    StatsNavigator nav;
    nav.open(StatsKind::Table, subjects(3), 9);
    CHECK(nav.subjectIndex() == 0);
}

TEST_CASE("StatsNavigator next and prev subject wrap")
{
    StatsNavigator nav;
    nav.open(StatsKind::Table, subjects(3), 0);

    nav.prevSubject();
    CHECK(nav.subjectIndex() == 2);
    nav.nextSubject();
    CHECK(nav.subjectIndex() == 0);
    nav.nextSubject();
    nav.nextSubject();
    CHECK(nav.subjectIndex() == 2);
    nav.nextSubject();
    CHECK(nav.subjectIndex() == 0);
}

TEST_CASE("StatsNavigator changing subject keeps the page and the view")
{
    StatsNavigator nav;
    nav.open(StatsKind::Player, subjects(3), 0);
    nav.nextPage();
    nav.nextPage();
    nav.toggleView();

    nav.nextSubject();
    CHECK(nav.pageIndex() == 2);
    CHECK(nav.view() == StatsView::AllTime);
}

TEST_CASE("StatsNavigator pages wrap and match the kind")
{
    StatsNavigator nav;
    nav.open(StatsKind::Table, subjects(1), 0);
    CHECK(nav.numPages() == 8);

    nav.prevPage();
    CHECK(nav.pageIndex() == 7);
    CHECK(nav.page().name == "Bank And Sessions");
    nav.nextPage();
    CHECK(nav.pageIndex() == 0);
    CHECK(nav.page().name == "Overview");

    nav.open(StatsKind::Player, subjects(1), 0);
    CHECK(nav.numPages() == 6);
    nav.prevPage();
    CHECK(nav.pageIndex() == 5);
}

TEST_CASE("StatsNavigator toggleView alternates and survives open")
{
    StatsNavigator nav;
    nav.open(StatsKind::Table, subjects(1), 0);
    CHECK(nav.view() == StatsView::Session);
    nav.toggleView();
    CHECK(nav.view() == StatsView::AllTime);

    nav.open(StatsKind::Player, subjects(2), 1);
    CHECK(nav.view() == StatsView::AllTime);
    nav.toggleView();
    CHECK(nav.view() == StatsView::Session);
}

TEST_CASE("StatsNavigator with no subjects does not move")
{
    StatsNavigator nav;
    nav.open(StatsKind::Table, {}, 0);
    CHECK_FALSE(nav.hasSubject());
    nav.nextSubject();
    nav.prevSubject();
    CHECK(nav.subjectIndex() == 0);
}

TEST_CASE("StatsNavigator open returns to the first page")
{
    StatsNavigator nav;
    nav.open(StatsKind::Table, subjects(2), 0);
    nav.nextPage();
    nav.open(StatsKind::Table, subjects(2), 1);
    CHECK(nav.pageIndex() == 0);
}

TEST_CASE("StatsNavigator names")
{
    CHECK(std::string(StatsNavigator::viewName(StatsView::Session)) == "Session");
    CHECK(std::string(StatsNavigator::viewName(StatsView::AllTime)) == "All-Time");
    CHECK(std::string(StatsNavigator::kindName(StatsKind::Table))   == "Table");
    CHECK(std::string(StatsNavigator::kindName(StatsKind::Player))  == "Player");
}

//----------------------------------------------------------------
