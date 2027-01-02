//----------------------------------------------------------------
//
// File: ConfigManager.cpp
//
//----------------------------------------------------------------

#include <controller/configuration/ConfigManager.h>
#include <iostream>
#include <map>
#include <stdexcept>
#include <controller/configuration/ConfigCommandLine.h>
#include <controller/configuration/ConfigDefaults.h>
#include <controller/configuration/ConfigEnv.h>
#include <controller/configuration/ConfigFiles.h>
#include <controller/core/Globals.h>
#include <gen/Logger.h>

using namespace Ctrl;

//----------------------------------------------------------------

ConfigManager::ConfigManager(int argc, char* argv[])
{
    try
    {
        // Add layers first. Order matters. Lookup later is in 
        // reverse order of adding.
        Gen::ConfigLayer defaultsLayer;
        Gen::ConfigLayer filesLayer;
        Gen::ConfigLayer envLayer;
        Gen::ConfigLayer cmdLineLayer;
        Gen::ConfigLayer sessionLayer;
        
        addLayer(LayerNameDefaults, defaultsLayer);
        addLayer(LayerNameFiles,    filesLayer);
        addLayer(LayerNameEnv,      envLayer);
        addLayer(LayerNameCmdLine,  cmdLineLayer);
        addLayer(LayerNameSession,  sessionLayer);   // Highest priority

        // Be aware that addLayer() does a make_shared<> which creates a
        // copy, so can't use these four layers directly anymore.
        
        // OK to now populate the layers in different order 
        // since some layers depend on others having content.

        ConfigDefaults::processDefaults(*this);
        ConfigCommandLine::processCmdLine(argc, argv, *this);
        ConfigEnv::processEnv(*this);
        ConfigFiles::processFiles(*this); // last since file locations are overridable
        // dumpConfig();   // Prints every resolved setting to the console.
                           // Uncomment to debug configuration.
    }
    catch(const std::exception& e)
    {
        const std::string diag = "Unable to process configuration. ";
        throw std::runtime_error(diag  + e.what());
    }
}

//----------------------------------------------------------------

AnimationSpeed
ConfigManager::animationSpeed() const
{
    const auto v = getString(KeyAnimationSpeed);
    if (!v) return AnimationSpeed::Normal;

    const auto speed = parseAnimationSpeed(*v);
    if (!speed)
    {
        LOG_WARN("Ignoring " + std::string(KeyAnimationSpeed) + ": \"" + *v +
                 "\" is not one of off, fast, normal or slow");
        return AnimationSpeed::Normal;
    }
    return *speed;
}

//----------------------------------------------------------------

namespace {

// A number such as 2.5 from the config. Not there or not a number: nothing.
std::optional<double>
readNumber(const Ctrl::ConfigManager& cfg, const char* key)
{
    const auto text = cfg.getString(key);
    if (!text) return std::nullopt;
    try
    {
        size_t used = 0;
        const double v = std::stod(*text, &used);
        if (used == text->size()) return v;
    }
    catch (const std::exception&)
    {
    }
    LOG_WARN("Ignoring " + std::string(key) + ": \"" + *text +
             "\" is not a number");
    return std::nullopt;
}

} // namespace

BuddyRollSettings
ConfigManager::buddyRollSettings() const
{
    BuddyRollSettings s;
    if (const auto v = getBool(KeyBuddiesAutomation))  s.automation = *v;
    if (const auto v = getBool(KeyBuddiesIdleStop))    s.idleStop   = *v;
    if (const auto v = readNumber(*this, KeyBuddiesRollDelay))   s.rollDelay   = *v;
    if (const auto v = readNumber(*this, KeyBuddiesRollJitter))  s.rollJitter  = *v;
    if (const auto v = readNumber(*this, KeyBuddiesIdleMinutes)) s.idleMinutes = *v;

    const std::string why = s.problems();
    if (!why.empty())
    {
        LOG_WARN("Using the default for out of range values: " + why);
        s.fixRanges();
    }
    return s;
}

//----------------------------------------------------------------

void
ConfigManager::setBuddyRollSettings(const BuddyRollSettings& in)
{
    BuddyRollSettings s = in;
    s.fixRanges();

    // Only what changed, so that what config.yaml says is not remembered
    const auto before = buddyRollSettings().words();
    for (const auto& [name, value] : s.words())
    {
        if (before.at(name) != value) set(LayerNameSession, KeyBuddies + name, value);
    }
}

//----------------------------------------------------------------

std::map<std::string, std::string>
ConfigManager::buddyRollsToRemember() const
{
    std::map<std::string, std::string> all;
    auto& session = const_cast<ConfigManager*>(this)->getLayer(LayerNameSession);
    for (const auto& [name, unused] : BuddyRollSettings{}.words())
    {
        auto value = session.get(KeyBuddies + name);              // Changed in this game,
        if (!value) value = getString(KeyBuddiesRemembered + name);   // or in one before
        if (value)  all[name] = *value;
    }
    return all;
}

//----------------------------------------------------------------

void
ConfigManager::setAnimationSpeed(AnimationSpeed speed)
{
    set(LayerNameSession, KeyAnimationSpeed, toString(speed));
}

//----------------------------------------------------------------

RollHistoryFormat
ConfigManager::rollHistoryFormat() const
{
    const auto v = getString(KeyRollHistoryFormat);
    if (!v) return RollHistoryFormat::Spaced;

    const auto f = parseRollHistoryFormat(*v);
    if (!f)
    {
        LOG_WARN("Ignoring " + std::string(KeyRollHistoryFormat) + ": \"" + *v +
                 "\" is not 1, 2, 3 or 4");
        return RollHistoryFormat::Spaced;
    }
    return *f;
}

//----------------------------------------------------------------

void
ConfigManager::setRollHistoryFormat(RollHistoryFormat format)
{
    set(LayerNameSession, KeyRollHistoryFormat, toString(format));
}

//----------------------------------------------------------------

std::optional<RollHistoryFormat>
ConfigManager::rollHistoryFormatToRemember() const
{
    if (auto v = const_cast<ConfigManager*>(this)->getLayer(LayerNameSession)
                     .get(KeyRollHistoryFormat))
    {
        return parseRollHistoryFormat(*v);
    }
    if (auto v = getString(KeyRollHistoryFormatRemembered))
    {
        return parseRollHistoryFormat(*v);
    }
    return std::nullopt;
}

//----------------------------------------------------------------

std::optional<AnimationSpeed>
ConfigManager::animationSpeedToRemember() const
{
    // Chosen while playing?
    if (auto v = const_cast<ConfigManager*>(this)->getLayer(LayerNameSession)
                     .get(KeyAnimationSpeed))
    {
        return parseAnimationSpeed(*v);
    }
    // Otherwise keep what the last game remembered
    if (auto v = getString(KeyAnimationSpeedRemembered))
    {
        return parseAnimationSpeed(*v);
    }
    return std::nullopt;
}

//----------------------------------------------------------------

void ConfigManager::dumpConfig()
{
    auto finalConfig = exportResolved();

    // Copy to a std::map to get sorted keys
    std::map<std::string, std::string> sortedConfig(
        finalConfig.begin(), finalConfig.end());

    std::cout << "\nResolved Config:\n";
    for (const auto& [key, value] : sortedConfig)
    {
        std::cout << key << " = " << value << '\n';
    }
}

//----------------------------------------------------------------
