//----------------------------------------------------------------
//
// File: StatsFormat.cpp
//
//----------------------------------------------------------------

#include <cui/core/StatsFormat.h>
#include <cstdio>

namespace Cui {
namespace StatsFormat {

const char* const Dash = "\xE2\x80\x94";   // U+2014

//----------------------------------------------------------------

std::string
count(unsigned long long n)
{
    std::string digits = std::to_string(n);
    std::string out;
    int run = 0;
    for (auto it = digits.rbegin(); it != digits.rend(); ++it)
    {
        if (run == 3)
        {
            out.insert(out.begin(), ',');
            run = 0;
        }
        out.insert(out.begin(), *it);
        run++;
    }
    return out;
}

//----------------------------------------------------------------

std::string
money(Gen::Money amount)
{
    return "$" + count(amount);
}

//----------------------------------------------------------------

std::string
signedMoney(long long amount)
{
    if (amount == 0) return "$0";
    const unsigned long long mag =
        (amount < 0) ? 0ULL - static_cast<unsigned long long>(amount)
                     : static_cast<unsigned long long>(amount);
    return std::string(amount < 0 ? "-$" : "+$") + count(mag);
}

//----------------------------------------------------------------

std::string
percent(unsigned long long part, unsigned long long whole)
{
    if (whole == 0) return Dash;
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.1f%%",
                  100.0 * static_cast<double>(part) /
                  static_cast<double>(whole));
    return buf;
}

//----------------------------------------------------------------

std::string
ratio(unsigned long long part, unsigned long long whole)
{
    if (whole == 0) return Dash;
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.1f",
                  static_cast<double>(part) / static_cast<double>(whole));
    return buf;
}

//----------------------------------------------------------------

std::string
signedPercent(long long part, unsigned long long whole)
{
    if (whole == 0) return Dash;
    char buf[32];
    std::snprintf(buf, sizeof buf, "%+.1f%%",
                  100.0 * static_cast<double>(part) /
                  static_cast<double>(whole));
    return buf;
}

//----------------------------------------------------------------

std::string
signedPoints(double points)
{
    char buf[32];
    std::snprintf(buf, sizeof buf, "%+.1f", points);
    std::string s = buf;
    if (s == "-0.0") s = "+0.0";             // No negative zero
    return s;
}

//----------------------------------------------------------------

std::string
average(unsigned long long total, unsigned long long count)
{
    if (count == 0) return Dash;
    const double v = static_cast<double>(total) / static_cast<double>(count);
    const unsigned long long cents =
        static_cast<unsigned long long>(v * 100.0 + 0.5);
    char buf[16];
    std::snprintf(buf, sizeof buf, ".%02llu", cents % 100);
    return "$" + StatsFormat::count(cents / 100) + buf;
}

//----------------------------------------------------------------

std::string
bar(double fraction, int width)
{
    if (width <= 0 || fraction <= 0.0) return {};
    if (fraction > 1.0) fraction = 1.0;

    int eighths = static_cast<int>(fraction * width * 8.0 + 0.5);
    if (eighths < 1) eighths = 1;             // A sliver, so it is seen

    static const char* const Partial[] = {
        "", "\xE2\x96\x8F", "\xE2\x96\x8E", "\xE2\x96\x8D",
        "\xE2\x96\x8C", "\xE2\x96\x8B", "\xE2\x96\x8A",
        "\xE2\x96\x89"
    };
    std::string out;
    for (int i = 0; i < eighths / 8; i++) out += "\xE2\x96\x88";   // Full
    out += Partial[eighths % 8];
    return out;
}

//----------------------------------------------------------------

std::vector<std::string>
wrap(const std::string& text, std::size_t width)
{
    std::vector<std::string> lines;
    std::string line;
    std::size_t pos = 0;
    while (pos < text.size())
    {
        while (pos < text.size() && text[pos] == ' ') pos++;
        const std::size_t end = text.find(' ', pos);
        const std::string word =
            text.substr(pos, end == std::string::npos ? end : end - pos);
        pos = (end == std::string::npos) ? text.size() : end;
        if (word.empty()) break;

        if (line.empty())
        {
            line = word;
        }
        else if (line.size() + 1 + word.size() <= width)
        {
            line += ' ' + word;
        }
        else
        {
            lines.push_back(std::move(line));
            line = word;
        }
    }
    if (!line.empty()) lines.push_back(std::move(line));
    return lines;
}

//----------------------------------------------------------------

std::string
moneyOrDash(Gen::Money amount)
{
    return (amount == 0) ? std::string(Dash) : money(amount);
}

//----------------------------------------------------------------

std::string
countOrDash(unsigned long long n)
{
    return (n == 0) ? std::string(Dash) : count(n);
}

//----------------------------------------------------------------

std::string
duration(Gen::Timepoint::Duration d)
{
    return Gen::Timepoint::formatDurationWithDays(d);
}

} // namespace StatsFormat
} // namespace Cui
//----------------------------------------------------------------
