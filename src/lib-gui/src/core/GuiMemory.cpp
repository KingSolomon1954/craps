//----------------------------------------------------------------
//
// File: GuiMemory.cpp
//
//----------------------------------------------------------------

#include <gui/core/GuiMemory.h>
#include <controller/configuration/YamlFile.h>
#include <gen/Logger.h>
#include <cmath>
#include <exception>
#include <string>
#include <system_error>

using namespace Gui;

namespace {

//----------------------------------------------------------------

std::optional<WindowPlace>
readPlace(const YAML::Node& node)
{
    if (!node || !node.IsMap()) return std::nullopt;   // Not there, or senseless
    try
    {
        const WindowPlace place{{node["x"].as<float>(), node["y"].as<float>()},
                                node["scale"].as<float>()};
        const bool fine = std::isfinite(place.corner.x) && std::isfinite(place.corner.y) &&
                          std::isfinite(place.scale) && place.scale > 0.0f;
        if (fine) return place;
    }
    catch (const YAML::Exception&) {}
    return std::nullopt;
}

//----------------------------------------------------------------

YAML::Node
writePlace(const WindowPlace& place)
{
    YAML::Node node;
    node["x"]     = place.corner.x;
    node["y"]     = place.corner.y;
    node["scale"] = place.scale;
    return node;
}

//----------------------------------------------------------------

std::optional<DesktopPlace>
readDesktopPlace(const YAML::Node& node)
{
    constexpr unsigned most = 16384u;
    if (!node || !node.IsMap()) return std::nullopt;   // Not there, or senseless
    try
    {
        const DesktopPlace place{{node["x"].as<int>(), node["y"].as<int>()},
                                 {node["width"].as<unsigned>(), node["height"].as<unsigned>()}};
        const bool fine = place.size.x > 0 && place.size.y > 0 &&
                          place.size.x <= most && place.size.y <= most;
        if (fine) return place;
    }
    catch (const YAML::Exception&) {}
    return std::nullopt;
}

//----------------------------------------------------------------

YAML::Node
writeDesktopPlace(const DesktopPlace& place)
{
    YAML::Node node;
    node["x"]      = place.corner.x;
    node["y"]      = place.corner.y;
    node["width"]  = place.size.x;
    node["height"] = place.size.y;
    return node;
}

//----------------------------------------------------------------
//
// A player whose hand makes no sense gets a new one.
//
PlayerHands::Looks
readHands(const YAML::Node& node)
{
    PlayerHands::Looks hands;
    if (!node || !node.IsMap()) return hands;
    for (const auto& entry : node)
    {
        if (!entry.first.IsScalar() || !entry.second.IsMap()) continue;
        const auto style = styleCalled(entry.second["style"].as<std::string>(""));
        const auto skin  = skinCalled(entry.second["skin"].as<std::string>(""));
        if (style && skin) hands[entry.first.Scalar()] = {*style, *skin};
    }
    return hands;
}

//----------------------------------------------------------------

YAML::Node
writeHands(const PlayerHands::Looks& hands)
{
    YAML::Node node(YAML::NodeType::Map);
    for (const auto& [player, look] : hands)
    {
        YAML::Node entry;
        entry["style"] = wordsFor(look.style);
        entry["skin"]  = wordsFor(look.skin);
        node[player]   = entry;
    }
    return node;
}

} // namespace

//----------------------------------------------------------------

GuiMemory
GuiMemory::load(const std::filesystem::path& stateDir)
{
    GuiMemory memory;
    const std::filesystem::path path = stateDir / fileName;
    std::error_code ignore;
    if (!std::filesystem::exists(path, ignore)) return memory;
    try
    {
        Ctrl::YamlFile file(path);
        file.load("settings");
        memory.betTips = file.getSection("settings")["betTips"].as<bool>(true);
        const float stay = file.getSection("settings")["diceStay"].as<float>(DiceShow::usualStay);
        if (std::isfinite(stay)) memory.diceStay = stay;
        memory.hands = readHands(file.getSection("hands"));
        const YAML::Node windows = file.getSection("windows");
        if (windows && windows.IsMap())
        {
            memory.progressive  = readPlace(windows["progressive"]);
            memory.deepRolls    = readPlace(windows["deepRolls"]);
            memory.hotKeys      = readPlace(windows["hotKeys"]);
            memory.dice         = readPlace(windows["dice"]);
            memory.statistics   = readDesktopPlace(windows["statistics"]);
            memory.help         = readDesktopPlace(windows["help"]);
        }
    }
    catch (const std::exception& e)
    {
        LOG_WARN(std::string("Ignoring what the windows were like: ") + e.what());
    }
    return memory;
}

//----------------------------------------------------------------

void
GuiMemory::save(const std::filesystem::path& stateDir) const
{
    YAML::Node settings;
    settings["betTips"]  = betTips;
    settings["diceStay"] = diceStay;
    YAML::Node windows(YAML::NodeType::Map);
    if (progressive)  windows["progressive"]  = writePlace(*progressive);
    if (deepRolls)    windows["deepRolls"]    = writePlace(*deepRolls);
    if (hotKeys)      windows["hotKeys"]      = writePlace(*hotKeys);
    if (dice)         windows["dice"]         = writePlace(*dice);
    if (statistics)   windows["statistics"]   = writeDesktopPlace(*statistics);
    if (help)         windows["help"]         = writeDesktopPlace(*help);

    Ctrl::YamlFile file(stateDir / fileName);
    file.setSection("settings", settings);
    file.setSection("windows", windows);
    file.setSection("hands", writeHands(hands));
    file.save();
}

//----------------------------------------------------------------
