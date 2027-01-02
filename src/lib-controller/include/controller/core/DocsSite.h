//----------------------------------------------------------------
//
// File: DocsSite.h
//
//----------------------------------------------------------------

#pragma once

#include <string>
#include <string_view>

namespace Ctrl {

/// Where the published documentation is. Both user interfaces point to it.
namespace DocsSite {

/// Each release has its own folder under this address, see docsBaseUrl().
inline constexpr std::string_view SiteRoot =
    "https://kingsolomon1954.github.io/craps/";

/// The user guide page, below a docsBaseUrl().
inline constexpr std::string_view UserGuidePath = "user-guide/user-guide.html";

/// The docs front page, below a docsBaseUrl().
inline constexpr std::string_view DocsTopPath = "index.html";

/// Address of the documentation that matches this build, ending in "/".
/// @p describe is BuildInfo::describe(). A release build reports its plain
/// version ("1.0.0", "1.0.0-rc.1") and gets that version's folder, "v1.0.0/".
/// A development build ("1.0.0+37.gabc1234") has no folder of its own and
/// gets "latest/".
std::string docsBaseUrl(std::string_view describe);

} // namespace DocsSite
} // namespace Ctrl

//----------------------------------------------------------------
