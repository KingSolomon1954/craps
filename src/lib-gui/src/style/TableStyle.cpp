//----------------------------------------------------------------
//
// File: TableStyle.cpp
//
//----------------------------------------------------------------

#include <gui/style/TableStyle.h>
#include <algorithm>
#include <ranges>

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
        .throwFelt  = {rgb(0x1a8a4c), rgb(0x0e4d2b)},
        .bumper     = rgb(0x227052),
        .win        = {rgb(0x5fe08a)},
        .lose       = {rgb(0xff7a70)},
        .point      = {rgb(0xd9a2ff)},
        .sevenOut   = {rgb(0xf5222f), rgb(0xd00f1e)},
        .pointOn    = {rgb(0x5f82e0), rgb(0x3f5fc0)},
        .emptyBar   = {rgb(0x33478c), rgb(0x283a78)},
        .gridLine   = {rgb(0x34487f)},
        .openSeat   = {rgb(0x8fc3a4)},
        .off        = {rgb(0x6f7fb8)},
        .hot        = {rgb(0x6b92ff), rgb(0x3f66dc)},
        .roll       = {rgb(0xc22a42), rgb(0x7d0c1b)},
        .rollDim    = {rgb(0x54202e), rgb(0x361019)},
        .rollHot    = {rgb(0xe8485f), rgb(0xa81a2c)},
        .windowTitle = {rgb(0xc22a55), rgb(0x5e0a22)},
        .betBox     = {rgb(0x2447b8), rgb(0x16307f)},
        .countBox   = {rgb(0x101c4a), rgb(0x080f2b)},
        .payBox     = {rgb(0x3b57b8), rgb(0x253a86)},
        .glint      = rgb(0x950030),
        .seats      = {rgb(0xff7043), rgb(0x4dd8f0), rgb(0xffd23f),
                       rgb(0x4cd964), rgb(0xe58cff), rgb(0x9fb2ea)},
        .chips      =
        {{
            {   1, {rgb(0xffffff), rgb(0xc4c4c4)} },
            {   5, {rgb(0xe0503f), rgb(0x9c2417)} },
            {  25, {rgb(0x2bab61), rgb(0x12602f)} },
            { 100, {rgb(0x4a4a4a), rgb(0x0c0c0c)} }
        }}
    };
}

//----------------------------------------------------------------

const ChipStyle&
TableStyle::chipFor(unsigned amount) const
{
    const auto down = chips | std::views::reverse;
    const auto it   = std::ranges::find_if(down, [&](const ChipStyle& chip)
    {
        return chip.value <= amount;
    });
    return it == down.end() ? chips.front() : *it;
}

//----------------------------------------------------------------
