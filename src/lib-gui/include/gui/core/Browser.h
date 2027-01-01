//----------------------------------------------------------------
//
// File: Browser.h
//
//----------------------------------------------------------------

#pragma once

#include <sys/types.h>
#include <string>
#include <vector>

namespace Gui {

class Browser
{
public:
    bool open(const std::string& address);  ///< False when there is nothing to open it with
    bool failed();                          ///< One that was started went wrong. Tells it once.

private:
    std::vector<pid_t> running_;
};

/*-----------------------------------------------------------*//**

@class Browser

@brief Opens an address in the user's web browser.

It starts xdg-open, which the desktops of Linux have, and does not wait for it. There is
no shell in between. A container or a remote login may not have it.

@li failed() is for once in each frame. It also cleans up after those that ended.

*/

} // namespace Gui

//----------------------------------------------------------------
