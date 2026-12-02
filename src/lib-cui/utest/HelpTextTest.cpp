//----------------------------------------------------------------
//
// File: HelpTextTest.cpp
//
//----------------------------------------------------------------

#include <cui/core/HelpText.h>
#include <gen/StringUtils.h>
#include <string>
#include <vector>
#include <doctest/doctest.h>

using namespace Cui;

namespace {

// Lines the way DialogMessage shows them.
std::vector<std::string>
wrapped(const std::string& text)
{
    std::vector<std::string> v;
    Gen::StringUtils::wrapFormattedString(text, HelpText::MaxLineWidth, v);
    return v;
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("HelpText: every text fits in a dialog on a minimum console")
{
    for (const auto& t : {HelpText::quickStart(), HelpText::keys(),
                          HelpText::userGuide(),
                          HelpText::about("Royal Craps v0.1.0-1")})
    {
        const auto lines = wrapped(t);
        CHECK(!lines.empty());
        CHECK(static_cast<int>(lines.size()) <= HelpText::MaxLines);
        for (const auto& l : lines)
            CHECK(static_cast<int>(l.size()) <= HelpText::MaxLineWidth);
    }
}

//----------------------------------------------------------------

TEST_CASE("HelpText: URLs are never broken across lines")
{
    for (const auto& t : {HelpText::userGuide(),
                          HelpText::about("Royal Craps v0.1.0-1")})
    {
        const auto lines = wrapped(t);
        bool found = false;
        for (const auto& l : lines)
            if (l.rfind("https://", 0) == 0)
            {
                found = true;
                CHECK(l.find(' ') == std::string::npos);
            }
        CHECK(found);
    }
}

//----------------------------------------------------------------

TEST_CASE("HelpText: user guide text carries the published guide address")
{
    CHECK(HelpText::userGuide().find(std::string(HelpText::UserGuideUrl))
          != std::string::npos);
    CHECK(HelpText::UserGuideUrl.rfind(HelpText::WebsiteUrl.substr(
              0, HelpText::WebsiteUrl.rfind('/') + 1), 0) == 0);
}

//----------------------------------------------------------------

TEST_CASE("HelpText: about starts with the version info")
{
    const auto lines = wrapped(HelpText::about("Royal Craps v1.2.3-4"));
    REQUIRE(!lines.empty());
    CHECK(lines[0] == "Royal Craps v1.2.3-4");
}

//----------------------------------------------------------------

TEST_CASE("HelpText: quick start names the keys it tells the player to press")
{
    const auto q = HelpText::quickStart();
    CHECK(q.find("Betting Menu") != std::string::npos);
    CHECK(q.find("Pass Line") != std::string::npos);
}

//----------------------------------------------------------------
