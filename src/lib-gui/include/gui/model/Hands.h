//----------------------------------------------------------------
//
// File: Hands.h
//
//----------------------------------------------------------------

#pragma once

#include <gui/model/ShownTable.h>
#include <cstddef>
#include <optional>
#include <vector>

namespace Gui {

/// One milestone, or the rolls between two of them
struct HandPart
{
    enum class Kind
    {
        ComeOut,       ///< Rolls that set no point
        Point,
        PointOn,       ///< Rolls that decided nothing
        Made,
        SevenOut
    };
    Kind                   kind = Kind::ComeOut;
    std::vector<ShownRoll> rolls;    ///< In the order they were rolled. One for a milestone.

    bool isMilestone() const { return kind != Kind::ComeOut && kind != Kind::PointOn; }
};

/// All the rolls of one shooter
struct Hand
{
    std::vector<HandPart> parts;     ///< In the order they were rolled
    std::size_t rolls  = 0;
    std::size_t made   = 0;          ///< Points
    bool        isOver = false;      ///< Ended with a seven out
    bool        isCut  = false;      ///< It may have begun before the history does
};

/// The hands in the roll history, newest first
std::vector<Hand> handsOf(const ShownTable& table);

/// Which has the most rolls, and the older one of two that do. Nothing when
/// there are not two to compare.
std::optional<std::size_t> longestHand(const std::vector<Hand>& hands);

} // namespace Gui

//----------------------------------------------------------------
