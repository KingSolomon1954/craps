//----------------------------------------------------------------
//
// File: HelpText.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/core/DocsSite.h>
#include <string>
#include <string_view>

namespace Cui {

/// Text and links shown by the Help menu. No ncurses here, so
/// it can be unit tested.
namespace HelpText {

/// The addresses of the documentation, see there
using Ctrl::DocsSite::SiteRoot;
using Ctrl::DocsSite::UserGuidePath;
using Ctrl::DocsSite::DocsTopPath;
using Ctrl::DocsSite::docsBaseUrl;

/// Widest line the text is written for. DialogMessage wraps at 76.
inline constexpr int MaxLineWidth = 76;

/// Most lines of detail text that a dialog can show on a console of
/// minimum size (41 rows, less the dialog's title and prompt rows).
inline constexpr int MaxLines = 34;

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
