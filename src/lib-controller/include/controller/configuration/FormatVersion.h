//----------------------------------------------------------------
//
// File: FormatVersion.h
//
//----------------------------------------------------------------

#pragma once

#include <stdexcept>
#include <string>
#include <yaml-cpp/yaml.h>

namespace Ctrl {
namespace FormatVersion {

/// The format of every YAML file the game reads and writes. See the
/// description at the end of this file.
constexpr int Current = 1;

/// The top level key that holds the format version.
constexpr const char* Key = "formatVersion";

//----------------------------------------------------------------
//
// Throws std::runtime_error when the document says it was written in
// a format newer than this program reads, or holds a version that is
// not a whole number of 1 or more. A document with no version, a
// document that is not a map, and an empty document are accepted:
// they are read as format 1.
//
inline void
check(const YAML::Node& root, const std::string& what)
{
    if (!root.IsDefined() || !root.IsMap() || !root[Key].IsDefined())
    {
        return;
    }
    int v = 0;
    try
    {
        v = root[Key].as<int>();
    }
    catch (const YAML::Exception&)
    {
        v = 0;
    }
    if (v < 1)
    {
        throw std::runtime_error(what + ": \"" + Key +
                                 "\" must be a whole number, 1 or more");
    }
    if (v > Current)
    {
        throw std::runtime_error(what + ": written in file format " +
            std::to_string(v) + ", but this version of Royal Craps reads up to " +
            "format " + std::to_string(Current) + ". Use a newer Royal Craps.");
    }
}

//----------------------------------------------------------------
//
// Sets the version on a document the program is about to write. Call
// it before adding anything else so the key comes first in the file.
//
inline void
stamp(YAML::Node& root)
{
    root[Key] = Current;
}

/*-----------------------------------------------------------*//**

@namespace Ctrl::FormatVersion

@brief The file format version carried by every YAML file

Every YAML file the game reads and writes has a top level key
@c formatVersion, first in the file. Version 1 is the format of the
first release. The files that carry it are the player files, the table
files, the players.yaml and tables.yaml manifests, state.yaml, and the
sys-config.yaml and default-config.yaml that ship with the game.

@li A reader accepts a file with no @c formatVersion and reads it as
    format 1, so a hand written file works.
@li A reader refuses a file with a newer version than it knows, with a
    message that says so, rather than guess at its meaning.
@li A writer always writes the current version.

Raise Current only for a change that an older release cannot read.
Every reader then keeps reading all earlier formats of the same major
version of the game; see etc/ReleaseProcessSpec.md.

*/

} // namespace FormatVersion
} // namespace Ctrl

//----------------------------------------------------------------
