//----------------------------------------------------------------
//
// File: HelpTextTest.cpp
//
//----------------------------------------------------------------

#include <cui/core/HelpText.h>
#include <gen/StringUtils.h>
#include <string>
#include <string_view>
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

const std::string kRelease    = HelpText::docsBaseUrl("1.0.0");
const std::string kPrerelease = HelpText::docsBaseUrl("1.0.0-rc.12");
const std::string kDev        = HelpText::docsBaseUrl("1.0.0+37.gabc1234.dirty");

} // namespace

//----------------------------------------------------------------

TEST_CASE("HelpText: every text fits in a dialog on a minimum console")
{
    for (const auto& t : {HelpText::quickStart(), HelpText::keys(),
                          HelpText::userGuide(kRelease),
                          HelpText::userGuide(kPrerelease),
                          HelpText::userGuide(kDev),
                          HelpText::about("Royal Craps v0.1.0-1", kRelease),
                          HelpText::about("Royal Craps v0.1.0-1", kPrerelease)})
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
    for (const auto& t : {HelpText::userGuide(kRelease),
                          HelpText::userGuide(kPrerelease),
                          HelpText::about("Royal Craps v0.1.0-1", kPrerelease)})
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

TEST_CASE("HelpText: a release points at its own version's docs")
{
    CHECK(kRelease == "https://kingsolomon1954.github.io/craps/v1.0.0/");
    CHECK(kPrerelease == "https://kingsolomon1954.github.io/craps/v1.0.0-rc.12/");
}

//----------------------------------------------------------------

TEST_CASE("HelpText: a development build points at the latest docs")
{
    const std::string latest = "https://kingsolomon1954.github.io/craps/latest/";
    CHECK(kDev == latest);
    CHECK(HelpText::docsBaseUrl("0.1.0+dev.gabc1234") == latest);
    CHECK(HelpText::docsBaseUrl("0.1.0+37.gabc1234") == latest);
    CHECK(HelpText::docsBaseUrl("") == latest);
}

//----------------------------------------------------------------

TEST_CASE("HelpText: user guide text carries the guide address of the build")
{
    const std::string guide = kRelease + std::string(HelpText::UserGuidePath);
    CHECK(HelpText::userGuide(kRelease).find(guide) != std::string::npos);
    CHECK(HelpText::userGuide(kDev).find(
          kDev + std::string(HelpText::UserGuidePath)) != std::string::npos);
}

//----------------------------------------------------------------

TEST_CASE("HelpText: a link too wide for the dialog falls back to the docs top")
{
    const std::string text = HelpText::userGuide(kPrerelease);
    CHECK(text.find(kPrerelease + std::string(HelpText::DocsTopPath))
          != std::string::npos);
    CHECK(text.find(std::string(HelpText::UserGuidePath)) == std::string::npos);
}

//----------------------------------------------------------------

TEST_CASE("HelpText: about carries the docs address")
{
    CHECK(HelpText::about("x", kRelease).find(
          kRelease + std::string(HelpText::DocsTopPath)) != std::string::npos);
}

//----------------------------------------------------------------

TEST_CASE("HelpText: about starts with the version info")
{
    const auto lines = wrapped(HelpText::about("Royal Craps v1.2.3-4", kRelease));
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
