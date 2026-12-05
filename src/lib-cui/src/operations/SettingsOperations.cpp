//----------------------------------------------------------------
//
// File: SettingsOperations.cpp
//
//----------------------------------------------------------------

#include <cui/operations/SettingsOperations.h>
#include <cui/core/CuiSender.h>
#include <controller/configuration/AnimationSpeed.h>
#include <controller/configuration/BuddyFollow.h>
#include <controller/core/CrapsReaders.h>
#include <controller/configuration/RollHistoryFormat.h>
#include <cctype>
#include <optional>
#include <string>

using namespace Cui;

namespace {

const char*
describe(Ctrl::BuddyFollow b)
{
    switch (b)
    {
    case Ctrl::BuddyFollow::Follow: return "buddies go to the new table with you";
    case Ctrl::BuddyFollow::Stay:   return "buddies leave the game";
    case Ctrl::BuddyFollow::Ask:    return "ask each time buddies are at the table";
    }
    return "";
}

const char*
label(Ctrl::BuddyFollow b)
{
    switch (b)
    {
    case Ctrl::BuddyFollow::Follow: return "Follow";
    case Ctrl::BuddyFollow::Stay:   return "Stay";
    case Ctrl::BuddyFollow::Ask:    return "Ask";
    }
    return "";
}

const char*
describe(Ctrl::AnimationSpeed s)
{
    switch (s)
    {
    case Ctrl::AnimationSpeed::Off:    return "no animation; the roll shows at once";
    case Ctrl::AnimationSpeed::Fast:   return "twice as fast as normal";
    case Ctrl::AnimationSpeed::Normal: return "the usual pace";
    case Ctrl::AnimationSpeed::Slow:   return "one and a half times slower";
    }
    return "";
}

std::string
label(Ctrl::AnimationSpeed s)
{
    std::string t = Ctrl::toString(s);
    t[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(t[0])));
    return t;
}

const char*
sample(Ctrl::RollHistoryFormat f)
{
    switch (f)
    {
    case Ctrl::RollHistoryFormat::Spaced:     return "7 8 6 10";
    case Ctrl::RollHistoryFormat::Commas:     return "7,8,6,10";
    case Ctrl::RollHistoryFormat::DiceJoined: return "7(34) 8(44) 6(33) 10(65)";
    case Ctrl::RollHistoryFormat::DiceComma:  return "7(3,4) 8(4,4) 6(3,3) 10(6,5)";
    }
    return "";
}

} // namespace

//----------------------------------------------------------------
//
// Buddy Follow
//

void
BuddyFollowOperation::start()
{
    const auto current = Ctrl::CrapsReaders::readBuddyFollow();

    std::vector<DialogPicker::Item> items;
    std::size_t index = 0;
    for (auto b : Ctrl::AllBuddyFollows)
    {
        DialogPicker::Item item;
        item.tag         = index++;
        item.text        = label(b);
        item.note        = (b == current) ? "(current)" : "";
        item.description = describe(b);
        items.push_back(std::move(item));
    }
    pickFrom("Buddies Follow on Table Switch", std::move(items));
}

//----------------------------------------------------------------

void
BuddyFollowOperation::onPick(bool accepted, const Craps::PlayerId&,
                             Craps::BetId, std::size_t tag)
{
    if (accepted && tag < Ctrl::AllBuddyFollows.size())
    {
        CuiSender::instance().reqSetBuddyFollow(Ctrl::AllBuddyFollows[tag]);
        say(Ctrl::GameMessage(Ctrl::MessageCategory::Feedback)
                .plain("Buddies on table switch: ")
                .info(label(Ctrl::AllBuddyFollows[tag])));
    }
    finish();
}

//----------------------------------------------------------------
//
// Animation Speed
//

void
AnimationSpeedOperation::start()
{
    const auto current = Ctrl::CrapsReaders::readAnimationSpeed();

    std::vector<DialogPicker::Item> items;
    std::size_t index = 0;
    for (auto s : Ctrl::AllAnimationSpeeds)
    {
        DialogPicker::Item item;
        item.tag         = index++;
        item.text        = label(s);
        item.note        = (s == current) ? "(current)" : "";
        item.description = describe(s);
        items.push_back(std::move(item));
    }
    pickFrom("Animation Speed", std::move(items));
}

//----------------------------------------------------------------

void
AnimationSpeedOperation::onPick(bool accepted, const Craps::PlayerId&,
                                Craps::BetId, std::size_t tag)
{
    if (accepted && tag < Ctrl::AllAnimationSpeeds.size())
    {
        CuiSender::instance().reqSetAnimationSpeed(
            Ctrl::AllAnimationSpeeds[tag]);
        say(Ctrl::GameMessage(Ctrl::MessageCategory::Feedback)
                .plain("Animation speed: ")
                .info(label(Ctrl::AllAnimationSpeeds[tag])));
    }
    finish();
}

//----------------------------------------------------------------
//
// Buddy Rolls
//

namespace {

// 10, 2.5, 0.25: no more digits than needed
std::string
number(double v)
{
    std::string t = std::to_string(v);
    while (t.back() == '0') t.pop_back();
    if (t.back() == '.') t.pop_back();
    return t;
}

const char* onOff(bool b) { return b ? "on" : "off"; }

// The whole of the text must be a plain number
std::optional<double>
parseNumber(const std::string& text)
{
    if (text.empty() ||
        text.find_first_not_of("0123456789.") != std::string::npos)
    {
        return std::nullopt;
    }
    try
    {
        std::size_t used = 0;
        const double v = std::stod(text, &used);
        if (used == text.size()) return v;
    }
    catch (const std::exception&) {}
    return std::nullopt;
}

std::string
rangeText(double lo, double hi, const char* unit)
{
    return number(lo) + " to " + number(hi) + " " + unit;
}

} // namespace

//----------------------------------------------------------------

void
BuddyRollsOperation::start()
{
    using S = Ctrl::BuddyRollSettings;
    settings_ = Ctrl::CrapsReaders::readBuddyRollSettings();

    auto item = [](std::size_t tag, const char* text, std::string note,
                   std::string description)
    {
        DialogPicker::Item i;
        i.tag         = tag;
        i.text        = text;
        i.note        = std::move(note);
        i.description = std::move(description);
        return i;
    };

    std::vector<DialogPicker::Item> items;
    items.push_back(item(0, "Buddies roll",
        onOff(settings_.automation),
        "off: you roll the dice for the buddies too"));
    items.push_back(item(1, "Roll delay",
        number(settings_.rollDelay) + " s",
        "wait after the dice land, " +
            rangeText(S::MinDelay, S::MaxDelay, "seconds")));
    items.push_back(item(2, "Roll jitter",
        number(settings_.rollJitter) + " s",
        "up to this much more, at random, " +
            rangeText(S::MinJitter, S::MaxJitter, "seconds")));
    items.push_back(item(3, "Idle stop",
        onOff(settings_.idleStop),
        "stop buddy rolls when you press no key"));
    items.push_back(item(4, "Idle time",
        number(settings_.idleMinutes) + " min",
        "how long that takes, " +
            rangeText(S::MinIdle, S::MaxIdle, "minutes")));

    pickFrom("Buddy Rolls", std::move(items), DialogPicker::Mode::Pick, last_);
}

//----------------------------------------------------------------

void
BuddyRollsOperation::onPick(bool accepted, const Craps::PlayerId&,
                            Craps::BetId, std::size_t tag)
{
    using S = Ctrl::BuddyRollSettings;
    if (!accepted || tag > 4)
    {
        finish();
        return;
    }
    last_ = tag;

    auto numeric = [this](const char* title, const char* unit, double now,
                          double lo, double hi)
    {
        askText(title, std::string("In ") + unit + ": ", number(now), 8,
            [lo, hi, unit](const std::string& text) -> std::string
            {
                const auto v = parseNumber(text);
                if (!v || *v < lo || *v > hi)
                {
                    return "Enter " + rangeText(lo, hi, unit) + ".";
                }
                return std::string();
            });
    };

    switch (tag)
    {
    case 0:
        settings_.automation = !settings_.automation;
        apply("Buddies roll: ", onOff(settings_.automation));
        break;
    case 1:
        numeric("Roll Delay", "seconds", settings_.rollDelay,
                S::MinDelay, S::MaxDelay);
        break;
    case 2:
        numeric("Roll Jitter", "seconds", settings_.rollJitter,
                S::MinJitter, S::MaxJitter);
        break;
    case 3:
        settings_.idleStop = !settings_.idleStop;
        apply("Idle stop: ", onOff(settings_.idleStop));
        break;
    case 4:
        numeric("Idle Time", "minutes", settings_.idleMinutes,
                S::MinIdle, S::MaxIdle);
        break;
    }
}

//----------------------------------------------------------------

void
BuddyRollsOperation::onText(bool accepted, const std::string& text)
{
    const auto v = accepted ? parseNumber(text) : std::nullopt;
    if (!v)
    {
        start();       // Cancelled. Back to the list.
        return;
    }

    switch (last_)
    {
    case 1:
        settings_.rollDelay = *v;
        apply("Buddy roll delay: ", number(*v) + " seconds");
        break;
    case 2:
        settings_.rollJitter = *v;
        apply("Buddy roll jitter: ", number(*v) + " seconds");
        break;
    default:
        settings_.idleMinutes = *v;
        apply("Buddy idle time: ", number(*v) + " minutes");
        break;
    }
}

//----------------------------------------------------------------

void
BuddyRollsOperation::apply(const char* what, const std::string& value)
{
    CuiSender::instance().reqSetBuddyRollSettings(settings_);
    say(Ctrl::GameMessage(Ctrl::MessageCategory::Feedback)
            .plain(what)
            .info(value));
    start();           // Show the list again with the new values
}

//----------------------------------------------------------------
//
// Roll History Format. Keys 1 to 4 pick directly.
//

void
RollHistoryFormatOperation::start()
{
    const auto current = Ctrl::CrapsReaders::readRollHistoryFormat();

    std::vector<DialogPicker::Item> items;
    std::size_t index = 0;
    for (auto f : Ctrl::AllRollHistoryFormats)
    {
        DialogPicker::Item item;
        item.tag         = index++;
        item.text        = sample(f);
        item.description = (f == current) ? "current" : "";
        items.push_back(std::move(item));
    }
    pickFrom("Format Roll History", std::move(items));
}

//----------------------------------------------------------------

void
RollHistoryFormatOperation::onPick(bool accepted, const Craps::PlayerId&,
                                   Craps::BetId, std::size_t tag)
{
    if (accepted && tag < Ctrl::AllRollHistoryFormats.size())
    {
        CuiSender::instance().reqSetRollHistoryFormat(
            Ctrl::AllRollHistoryFormats[tag]);
        say(Ctrl::GameMessage(Ctrl::MessageCategory::Feedback)
                .plain("Roll history format: ")
                .info(sample(Ctrl::AllRollHistoryFormats[tag])));
    }
    finish();
}

//----------------------------------------------------------------
