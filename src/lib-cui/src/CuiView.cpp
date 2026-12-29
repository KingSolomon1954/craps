//----------------------------------------------------------------
//
// File: CuiView.cpp
//
//----------------------------------------------------------------

#include <cui/CuiView.h>
#include <cui/CuiMain.h>

using namespace Cui;

//----------------------------------------------------------------

void
CuiView::start()
{
    (void) CuiMain::instance();  // Just reference it so it can init
}

//----------------------------------------------------------------

void
CuiView::shutdown()
{
    CuiMain::instance().shutdown();
}

//----------------------------------------------------------------
