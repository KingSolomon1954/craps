//----------------------------------------------------------------
//
// File: HelpText.h
//
//----------------------------------------------------------------

#pragma once

#include <string>
#include <string_view>

namespace Cui {

/// Text and links shown by the Help menu. No ncurses here, so
/// it can be unit tested.
namespace HelpText {

/// Where the published documentation lives. Each release has its own
/// folder under this address, see docsBaseUrl().
inline constexpr std::string_view SiteRoot =
    "https://kingsolomon1954.github.io/craps/";

/// The user guide page, below a docsBaseUrl().
inline constexpr std::string_view UserGuidePath = "user-guide/user-guide.html";

/// The docs front page, below a docsBaseUrl().
inline constexpr std::string_view DocsTopPath = "index.html";

/// Widest line the text is written for. DialogMessage wraps at 76.
inline constexpr int MaxLineWidth = 76;

/// Most lines of detail text that a dialog can show on a console of
/// minimum size (41 rows, less the dialog's title and prompt rows).
inline constexpr int MaxLines = 34;

/// Address of the documentation that matches this build, ending in "/".
/// @p describe is BuildInfo::describe(). A release build reports its plain
/// version ("1.0.0", "1.0.0-rc.1") and gets that version's folder, "v1.0.0/".
/// A development build ("1.0.0+37.gabc1234") has no folder of its own and
/// gets "latest/".
std::string docsBaseUrl(std::string_view describe);

/// A short course in craps and how to start playing here.
std::string quickStart();

/// What the keys do on the table, in the menus and on the full screens.
std::string keys();

/// Message that shows the user guide link. @p docsBaseUrl is docsBaseUrl().
std::string userGuide(const std::string& docsBaseUrl);

/// Name, version, website and license. @p versionInfo is
/// BuildInfo::shortInfo(), @p docsBaseUrl is docsBaseUrl().
std::string about(const std::string& versionInfo,
                  const std::string& docsBaseUrl);

} // namespace HelpText
} // namespace Cui

//----------------------------------------------------------------
