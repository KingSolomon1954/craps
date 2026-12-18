//----------------------------------------------------------------
//
// File: MessageLogTest.cpp
//
//----------------------------------------------------------------

#include <doctest/doctest.h>
#include <cui/core/MessageLog.h>

using namespace Cui;
using Ctrl::GameMessage;
using Ctrl::MessageCategory;
using Ctrl::MessageStyle;

namespace {

GameMessage msg(const std::string& t)
{
    return GameMessage(MessageCategory::Bet).plain(t);
}

std::string rowText(const MessageRow& r)
{
    std::string s;
    for (const auto& seg : r) s += seg.text;
    return s;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("MessageLog wrap: short message is one row")
{
    auto rows = MessageLog::wrap(msg("Alice bets $25"), 20);
    REQUIRE(rows.size() == 1);
    CHECK(rowText(rows[0]) == "Alice bets $25");
}

TEST_CASE("MessageLog wrap: long message wraps on words with indent")
{
    auto rows = MessageLog::wrap(msg("aaaa bbbb cccc dddd"), 12);
    REQUIRE(rows.size() == 2);
    CHECK(rowText(rows[0]) == "aaaa bbbb");
    CHECK(rowText(rows[1]) == "  cccc dddd");
}

TEST_CASE("MessageLog wrap: word longer than a row is split")
{
    auto rows = MessageLog::wrap(msg("abcdefghijklmnop"), 10);
    REQUIRE(rows.size() == 2);
    CHECK(rowText(rows[0]) == "abcdefghij");
    CHECK(rowText(rows[1]) == "  klmnop");
}

TEST_CASE("MessageLog wrap: styles survive and rows keep the category")
{
    GameMessage m(MessageCategory::Table);
    m.plain("Seven out, ").lose("$40").plain(" lost");
    auto rows = MessageLog::wrap(m, 40);
    REQUIRE(rows.size() == 1);
    REQUIRE(rows[0].size() == 3);
    CHECK(rows[0][1].style == MessageStyle::Lose);
    CHECK(rows[0].category == MessageCategory::Table);
}

TEST_CASE("MessageLog: newest last")
{
    MessageLog log;
    log.setViewport(20, 5);
    log.post(msg("one"));
    log.post(msg("two"));
    auto rows = log.visibleRows();
    REQUIRE(rows.size() == 2);
    CHECK(rowText(rows[0]) == "one");
    CHECK(rowText(rows[1]) == "two");
}

TEST_CASE("MessageLog: a full view shows the newest rows, in order")
{
    MessageLog log;
    log.setViewport(12, 3);
    log.post(msg("old"));
    log.post(msg("aaaa bbbb cccc dddd"));     // 2 rows
    log.post(msg("new"));
    auto rows = log.visibleRows();
    REQUIRE(rows.size() == 3);
    CHECK(rowText(rows[0]) == "aaaa bbbb");
    CHECK(rowText(rows[1]) == "  cccc dddd");
    CHECK(rowText(rows[2]) == "new");
}

TEST_CASE("MessageLog: blank messages are ignored")
{
    MessageLog log;
    log.post(msg("   "));
    log.post(GameMessage(MessageCategory::Bet));
    CHECK(log.empty());
}

TEST_CASE("MessageLog: capacity drops the oldest")
{
    MessageLog log;
    log.setViewport(20, 5);
    for (std::size_t i = 0; i < MessageLog::Capacity + 10; ++i)
        log.post(msg("m" + std::to_string(i)));
    CHECK(log.size() == MessageLog::Capacity);
    log.scrollToOldest();
    auto rows = log.visibleRows();
    CHECK(rowText(rows.front()) == "m10");
}

TEST_CASE("MessageLog: scrolling clamps at both ends")
{
    MessageLog log;
    log.setViewport(20, 3);
    for (int i = 0; i < 10; ++i) log.post(msg("m" + std::to_string(i)));

    log.scrollNewer();
    CHECK(log.offset() == 0);
    CHECK_FALSE(log.newerBelow());
    CHECK(log.olderAbove());

    log.scrollOlder(2);
    CHECK(log.offset() == 2);
    CHECK(log.newerBelow());
    CHECK(rowText(log.visibleRows().back()) == "m7");

    log.scrollOlder(100);
    CHECK(log.offset() == 7);
    CHECK_FALSE(log.olderAbove());
    CHECK(rowText(log.visibleRows().front()) == "m0");

    log.scrollToNewest();
    CHECK(log.offset() == 0);
}

TEST_CASE("MessageLog: paging moves a viewport height")
{
    MessageLog log;
    log.setViewport(20, 3);
    for (int i = 0; i < 10; ++i) log.post(msg("m" + std::to_string(i)));
    log.pageOlder();
    CHECK(log.offset() == 3);
    log.pageNewer();
    CHECK(log.offset() == 0);
}

TEST_CASE("MessageLog: a new message does not move a scrolled-back view")
{
    MessageLog log;
    log.setViewport(20, 3);
    for (int i = 0; i < 10; ++i) log.post(msg("m" + std::to_string(i)));
    log.scrollOlder(2);
    const std::string before = rowText(log.visibleRows()[0]);
    log.post(msg("fresh"));
    CHECK(rowText(log.visibleRows()[0]) == before);

    log.scrollToNewest();
    CHECK(rowText(log.visibleRows().back()) == "fresh");
}

TEST_CASE("MessageLog: multi-row messages count by rows")
{
    MessageLog log;
    log.setViewport(12, 2);
    log.post(msg("aaaa bbbb cccc dddd"));     // 2 rows
    log.post(msg("x"));                       // 1 row
    CHECK(log.totalRows() == 3);
    CHECK(log.olderAbove());
    log.scrollOlder();
    CHECK(rowText(log.visibleRows()[0]) == "aaaa bbbb");
}

//----------------------------------------------------------------
