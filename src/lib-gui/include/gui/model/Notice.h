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
    std::string words;
    bool        good = true;    ///< False when something was refused
};

} // namespace Gui

//----------------------------------------------------------------
