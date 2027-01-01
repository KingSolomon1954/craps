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
    if (!node.IsMap()) return std::nullopt;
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
        const YAML::Node windows = file.getSection("windows");
        if (windows.IsMap())
        {
            memory.progressive  = readPlace(windows["progressive"]);
            memory.deepRolls    = readPlace(windows["deepRolls"]);
            memory.shooterHands = readPlace(windows["shooterHands"]);
            memory.diceStats    = readPlace(windows["diceStats"]);
            memory.hotKeys      = readPlace(windows["hotKeys"]);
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
    settings["betTips"] = betTips;
    YAML::Node windows(YAML::NodeType::Map);
    if (progressive)  windows["progressive"]  = writePlace(*progressive);
    if (deepRolls)    windows["deepRolls"]    = writePlace(*deepRolls);
    if (shooterHands) windows["shooterHands"] = writePlace(*shooterHands);
    if (diceStats)    windows["diceStats"]    = writePlace(*diceStats);
    if (hotKeys)      windows["hotKeys"]      = writePlace(*hotKeys);

    Ctrl::YamlFile file(stateDir / fileName);
    file.setSection("settings", settings);
    file.setSection("windows", windows);
    file.save();
}

//----------------------------------------------------------------
