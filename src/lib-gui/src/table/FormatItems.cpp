//----------------------------------------------------------------
//
// File: FormatItems.cpp
//
//----------------------------------------------------------------

#include <gui/table/FormatItems.h>
#include <gui/model/ShownTable.h>
#include <gui/table/Words.h>
#include <array>
#include <string>

using namespace Gui;
using Ctrl::RollHistoryFormat;

namespace {

//----------------------------------------------------------------
//
// The console uses the same numbers.
//
char
keyOf(RollHistoryFormat format)
{
    return Ctrl::toString(format).front();
}

//----------------------------------------------------------------

std::string
example(RollHistoryFormat format)
{
    constexpr std::array<ShownRoll, 4> rolls{{{3, 4}, {4, 4}, {5, 1}, {6, 4}}};
    std::string words;
    for (const ShownRoll& roll : rolls)
    {
        if (!words.empty() && words.back() != ',') words += ' ';
        words += rollWords(roll, format);
    }
    if (words.back() == ',') words.pop_back();
    return words;
}

} // namespace

//----------------------------------------------------------------

Menu
Gui::formatMenu(RollHistoryFormat now)
{
    Menu menu;
    menu.title = "Format Roll History";
    for (RollHistoryFormat format : Ctrl::AllRollHistoryFormats)
    {
        menu.items.push_back({keyOf(format), example(format), "", format == now});
    }
    menu.items.push_back({MenuItem::escape, "Back"});
    return menu;
}

//----------------------------------------------------------------

std::optional<RollHistoryFormat>
Gui::formatFor(char key)
{
    return Ctrl::parseRollHistoryFormat(std::string(1, key));
}

//----------------------------------------------------------------
