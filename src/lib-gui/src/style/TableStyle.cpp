//----------------------------------------------------------------
//
// File: TableStyle.cpp
//
//----------------------------------------------------------------

#include <gui/style/TableStyle.h>

using namespace Gui;

//----------------------------------------------------------------

TableStyle
TableStyle::royalBlue()
{
    auto rgb = [](std::uint32_t c) { return sf::Color((c << 8) | 0xffu); };
    return TableStyle
    {
        .background = rgb(0x050b24),
        .felt       = {{960.0f, 480.0f},  980.0f, rgb(0x2045b8), rgb(0x11276f)},
        .rail       = {{960.0f, 520.0f}, 1080.0f, rgb(0x127342), rgb(0x042414),
                       0.6f},
        .feltTitle  = {rgb(0x2445a8), rgb(0x132a78)},
        .bar        = {rgb(0x1a2f78), rgb(0x070f2e)},
        .gold       = {rgb(0xfff3b0), rgb(0xf0c63f), rgb(0xc08e1c)},
        .white      = {sf::Color::White},
        .die        = {rgb(0xe0304a), rgb(0x970f20)},
        .dieEdge    = {rgb(0x5c0a14)},
        .win        = {rgb(0x5fe08a)},
        .lose       = {rgb(0xff7a70)},
        .point      = {rgb(0xd9a2ff)},
        .openSeat   = {rgb(0x8fc3a4)},
        .seats      = {rgb(0xff7043), rgb(0x4dd8f0), rgb(0xffd23f),
                       rgb(0x4cd964), rgb(0xe58cff), rgb(0x9fb2ea)}
    };
}

//----------------------------------------------------------------
