//----------------------------------------------------------------
//
// File: DocsSite.cpp
//
//----------------------------------------------------------------

#include <controller/core/DocsSite.h>

//----------------------------------------------------------------

std::string
Ctrl::DocsSite::docsBaseUrl(std::string_view describe)
{
    if (describe.empty() || describe.find('+') != std::string_view::npos)
        return std::string(SiteRoot) + "latest/";
    return std::string(SiteRoot) + "v" + std::string(describe) + "/";
}

//----------------------------------------------------------------
