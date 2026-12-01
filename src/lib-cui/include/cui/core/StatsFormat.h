//----------------------------------------------------------------
//
// File: StatsFormat.h
//
//----------------------------------------------------------------
#pragma once

#include <gen/MoneyUtils.h>
#include <gen/Timepoint.h>
#include <string>
#include <vector>

namespace Cui {

/// Text for numbers on the Statistics screens. No ncurses.
namespace StatsFormat {

/// What is shown when there is nothing to show, rather than zero.
extern const char* const Dash;     // an em dash

/// 1234567 -> "1,234,567"
std::string count(unsigned long long n);

/// 1234 -> "$1,234"
std::string money(Gen::Money amount);

/// 1234 -> "+$1,234", -50 -> "-$50", 0 -> "$0"
std::string signedMoney(long long amount);

/// Share of a whole as a percent with one decimal: (1, 3) -> "33.3%".
/// A whole of zero gives the Dash.
std::string percent(unsigned long long part, unsigned long long whole);

/// part / whole with one decimal: (7, 2) -> "3.5". A whole of zero gives
/// the Dash.
std::string ratio(unsigned long long part, unsigned long long whole);

/// Like percent() but with a sign: (5, 100) -> "+5.0%", (-4, 100) ->
/// "-4.0%". A whole of zero gives the Dash.
std::string signedPercent(long long part, unsigned long long whole);

/// A difference in percentage points with a sign and one decimal:
/// 2.54 -> "+2.5", -1.8 -> "-1.8".
std::string signedPoints(double points);

/// An average amount with cents: (125, 10) -> "$12.50". A count of zero
/// gives the Dash.
std::string average(unsigned long long total, unsigned long long count);

/// A horizontal bar. fraction is 0 to 1 of width columns, drawn in block
/// characters with eighths, so (0.5, 10) is five full blocks. Always
/// shorter than or equal to width columns; a fraction above zero shows at
/// least a sliver.
std::string bar(double fraction, int width);

/// Break text into lines of at most width columns, between words. A word
/// longer than the width gets a line of its own.
std::vector<std::string> wrap(const std::string& text, std::size_t width);

/// "$1,234", or the Dash when it is zero.
std::string moneyOrDash(Gen::Money amount);

/// A count, or the Dash when it is zero.
std::string countOrDash(unsigned long long n);

/// "0d 01:33:08"
std::string duration(Gen::Timepoint::Duration d);

} // namespace StatsFormat
} // namespace Cui
//----------------------------------------------------------------
