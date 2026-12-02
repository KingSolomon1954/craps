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

/// Where the published website lives.
inline constexpr std::string_view WebsiteUrl =
    "https://kingsolomon1954.github.io/craps/index.html";

/// Where the published user guide lives.
inline constexpr std::string_view UserGuideUrl =
    "https://kingsolomon1954.github.io/craps/user-guide/user-guide.html";

/// Widest line the text is written for. DialogMessage wraps at 76.
inline constexpr int MaxLineWidth = 76;

/// Most lines of detail text that a dialog can show on a console of
/// minimum size (41 rows, less the dialog's title and prompt rows).
inline constexpr int MaxLines = 34;

/// A short course in craps and how to start playing here.
std::string quickStart();

/// What the keys do on the table, in the menus and on the full screens.
std::string keys();

/// Message that shows the user guide link.
std::string userGuide();

/// Name, version, website and license. @p versionInfo is
/// BuildInfo::shortInfo().
std::string about(const std::string& versionInfo);

} // namespace HelpText
} // namespace Cui

//----------------------------------------------------------------
