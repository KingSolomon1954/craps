//----------------------------------------------------------------
//
// File: ConfigCommandLineTest.cpp
//
//----------------------------------------------------------------

#include <controller/configuration/ConfigCommandLine.h>
#include <doctest/doctest.h>
#include <vector>

using namespace Ctrl;

namespace {

// Builds an argv from literals and asks the question.
bool isInfo(std::vector<const char*> args)
{
    std::vector<char*> argv;
    for (const char* a : args) argv.push_back(const_cast<char*>(a));
    return ConfigCommandLine::isInfoRequest(static_cast<int>(argv.size()),
                                            argv.data());
}

} // namespace

//----------------------------------------------------------------

TEST_CASE("ConfigCommandLine: info request is recognized")
{
    CHECK(isInfo({"royalcraps", "--version"}));
    CHECK(isInfo({"royalcraps", "-v"}));
    CHECK(isInfo({"royalcraps", "--help"}));
    CHECK(isInfo({"royalcraps", "-h"}));
    CHECK(isInfo({"royalcraps", "--debug", "--trace", "--version"}));
    CHECK(isInfo({"royalcraps", "--usr-config-dir", "x", "-h", "--debug"}));
}

//----------------------------------------------------------------

TEST_CASE("ConfigCommandLine: other command lines are not info requests")
{
    CHECK_FALSE(isInfo({"royalcraps"}));
    CHECK_FALSE(isInfo({"royalcraps", "--debug", "--trace"}));
    CHECK_FALSE(isInfo({"royalcraps", "--versions"}));
    CHECK_FALSE(isInfo({"royalcraps", "--sys-config-dir", "assets"}));
    // The program name itself is not an argument.
    CHECK_FALSE(isInfo({"--version"}));
    // Nothing after a lone "--" counts.
    CHECK_FALSE(isInfo({"royalcraps", "--", "--version"}));
}

//----------------------------------------------------------------
