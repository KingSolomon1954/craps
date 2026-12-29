//----------------------------------------------------------------
//
// File: CuiView.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/core/View.h>

namespace Cui
{

class CuiView : public Ctrl::View
{
public:
    /// @name Lifecycle
    /// @{
    void start() override;
    void shutdown() override;
    /// @}
};

/*-----------------------------------------------------------*//**

@class CuiView

@brief Starts and stops the Console UI for GameMain.

*/

} // namespace Cui

//----------------------------------------------------------------
