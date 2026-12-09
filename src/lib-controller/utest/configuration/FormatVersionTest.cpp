//----------------------------------------------------------------
//
// File: FormatVersionTest.cpp
//
//----------------------------------------------------------------

#include <controller/configuration/FormatVersion.h>
#include <doctest/doctest.h>
#include <string>
#include <yaml-cpp/yaml.h>

using namespace Ctrl;

//----------------------------------------------------------------

TEST_CASE("FormatVersion: accepts a missing version and the current one")
{
    CHECK_NOTHROW(FormatVersion::check(YAML::Load("a: 1"), "x"));
    CHECK_NOTHROW(FormatVersion::check(YAML::Load(""), "x"));
    CHECK_NOTHROW(FormatVersion::check(YAML::Load("[1, 2]"), "x"));
    CHECK_NOTHROW(FormatVersion::check(YAML::Load("formatVersion: 1\na: 1"), "x"));
}

//----------------------------------------------------------------

TEST_CASE("FormatVersion: refuses newer and invalid versions, naming the file")
{
    const YAML::Node newer = YAML::Load("formatVersion: 99");
    try
    {
        FormatVersion::check(newer, "thing.yaml");
        FAIL("expected an exception");
    }
    catch (const std::runtime_error& e)
    {
        const std::string m = e.what();
        CHECK(m.find("thing.yaml") != std::string::npos);
        CHECK(m.find("format 99") != std::string::npos);
    }

    CHECK_THROWS_AS(FormatVersion::check(YAML::Load("formatVersion: 0"), "x"),
                    std::runtime_error);
    CHECK_THROWS_AS(FormatVersion::check(YAML::Load("formatVersion: -3"), "x"),
                    std::runtime_error);
    CHECK_THROWS_AS(FormatVersion::check(YAML::Load("formatVersion: two"), "x"),
                    std::runtime_error);
}

//----------------------------------------------------------------

TEST_CASE("FormatVersion: stamp writes the current version first")
{
    YAML::Node root;
    FormatVersion::stamp(root);
    root["other"] = 1;
    CHECK(root[FormatVersion::Key].as<int>() == FormatVersion::Current);

    YAML::Emitter out;
    out << root;
    CHECK(std::string(out.c_str()).rfind("formatVersion: 1", 0) == 0);
}

//----------------------------------------------------------------
