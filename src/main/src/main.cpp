//----------------------------------------------------------------
//
// File: main.cpp
//
//----------------------------------------------------------------

#include <controller/core/GameMain.h>
#include <cui/CuiView.h>
#include <exception>
#include <iostream>

//----------------------------------------------------------------

int
main(int argc, char* argv[])
{
    try
    {
        Cui::CuiView view;
        Ctrl::GameMain craps(argc, argv, view);
    }
    catch (const std::exception& e)
    {
        std::cerr << "Exception: " << e.what() << "\n";
        return 1;
    }
    catch (...)
    {
        std::cerr << "Exception: Unknown exception\n";
        return 1;
    }
    return 0;
}

//----------------------------------------------------------------
