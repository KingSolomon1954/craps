//----------------------------------------------------------------
//
// File: Notice.h
//
//----------------------------------------------------------------

#pragma once

#include <string>

namespace Gui {

/// A few words for the user, shown for a short time
struct Notice
{
    std::string words;          ///< Can be several lines
    bool        good = true;    ///< False when something was not done
};

} // namespace Gui

//----------------------------------------------------------------
