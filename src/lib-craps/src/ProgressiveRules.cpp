//----------------------------------------------------------------
//
// File: ProgressiveRules.cpp
//
//----------------------------------------------------------------

#include <craps/ProgressiveRules.h>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <stdexcept>
#include <vector>

using namespace Craps;

//----------------------------------------------------------------

ProgressiveLadder
ProgressiveRules::ladderFor(ProgressiveKind kind, unsigned number) const
{
    const std::string name = EnumProgressiveKind::toString(kind);
    if (number != 0)
    {
        const auto it = ladders.find(name + std::to_string(number));
        if (it != ladders.end()) return it->second;
    }
    const auto it = ladders.find(name);
    if (it != ladders.end()) return it->second;
    return ProgressiveLadder::standard(kind, number);
}

//----------------------------------------------------------------

bool
ProgressiveRules::worksOnComeOut(ProgressiveKind kind) const
{
    switch (kind)
    {
    case ProgressiveKind::PlaceRun:     return placeRunComeOut;
    case ProgressiveKind::DontPlaceRun: return dontPlaceRunComeOut;
    case ProgressiveKind::HardwayRun:   return hardwayRunComeOut;
    case ProgressiveKind::EasywayRun:   return easywayRunComeOut;
    default:                            return false;
    }
}

//----------------------------------------------------------------

Gen::Money
ProgressiveRules::winFor(Gen::Money wager, unsigned centi)
{
    const std::uint64_t raw = static_cast<std::uint64_t>(wager) * centi;
    return static_cast<Gen::Money>(raw / 100);
}

//----------------------------------------------------------------

std::string
ProgressiveRules::checkWager(Gen::Money amount) const
{
    if (amount < wager.minimum)
        return "A progressive bet must be at least $" +
               std::to_string(wager.minimum) + ".";
    if (amount > wager.maximum)
        return "A progressive bet may be at most $" +
               std::to_string(wager.maximum) + ".";
    if ((amount - wager.minimum) % wager.increment != 0)
        return "A progressive bet must be $" +
               std::to_string(wager.minimum) + " plus a multiple of $" +
               std::to_string(wager.increment) + ".";
    return {};
}

//----------------------------------------------------------------

YAML::Node
ProgressiveRules::toYAML() const
{
    YAML::Node node;
    node["minimum"]   = wager.minimum;
    node["maximum"]   = wager.maximum;
    node["increment"] = wager.increment;

    YAML::Node comeOut;
    comeOut["PlaceRun"]     = placeRunComeOut;
    comeOut["DontPlaceRun"] = dontPlaceRunComeOut;
    comeOut["HardwayRun"]   = hardwayRunComeOut;
    comeOut["EasywayRun"]   = easywayRunComeOut;
    node["worksOnComeOut"] = comeOut;

    if (!ladders.empty())
    {
        YAML::Node all;
        for (const auto& [name, ladder] : ladders)
        {
            YAML::Node entry;
            YAML::Node tiers(YAML::NodeType::Sequence);
            for (const auto& t : ladder.tiers())
            {
                YAML::Node tier;
                tier["count"] = t.count;
                tier["centi"] = t.centi;
                tiers.push_back(tier);
            }
            entry["tiers"] = tiers;
            if (ladder.hasRoyal()) entry["royal"] = ladder.royalCenti();
            all[name] = entry;
        }
        node["ladders"] = all;
    }
    return node;
}

//----------------------------------------------------------------

void
ProgressiveRules::fromYAML(const YAML::Node& node)
{
    if (!node || node.IsNull()) return;
    if (!node.IsMap())
        throw std::runtime_error("TableRules.progressive must be a map");

    if (node["minimum"])   wager.minimum   = node["minimum"].as<Gen::Money>();
    if (node["maximum"])   wager.maximum   = node["maximum"].as<Gen::Money>();
    // A table file from before the limit may say more
    wager.maximum = std::min(wager.maximum, MaxWager);
    if (node["increment"]) wager.increment = node["increment"].as<Gen::Money>();

    if (const auto comeOut = node["worksOnComeOut"])
    {
        if (!comeOut.IsMap())
            throw std::runtime_error("progressive.worksOnComeOut must be a map");
        if (comeOut["PlaceRun"])     placeRunComeOut     = comeOut["PlaceRun"].as<bool>();
        if (comeOut["DontPlaceRun"]) dontPlaceRunComeOut = comeOut["DontPlaceRun"].as<bool>();
        if (comeOut["HardwayRun"])   hardwayRunComeOut   = comeOut["HardwayRun"].as<bool>();
        if (comeOut["EasywayRun"])   easywayRunComeOut   = comeOut["EasywayRun"].as<bool>();
    }

    if (const auto all = node["ladders"])
    {
        if (!all.IsMap())
            throw std::runtime_error("progressive.ladders must be a map");
        ladders.clear();
        for (const auto& kv : all)
        {
            const auto name = kv.first.as<std::string>();
            const auto entry = kv.second;
            std::vector<ProgressiveTier> tiers;
            if (const auto seq = entry["tiers"])
            {
                if (!seq.IsSequence())
                    throw std::runtime_error("progressive.ladders." + name +
                                             ".tiers must be a list");
                for (const auto& t : seq)
                    tiers.push_back({t["count"].as<unsigned>(),
                                     t["centi"].as<unsigned>()});
            }
            const unsigned royal =
                entry["royal"] ? entry["royal"].as<unsigned>() : 0u;
            ladders[name] = ProgressiveLadder(std::move(tiers), royal);
        }
    }
    validate();
}

//----------------------------------------------------------------

void
ProgressiveRules::validate() const
{
    if (wager.increment == 0 || wager.maximum < wager.minimum ||
        wager.minimum == 0)
        throw std::runtime_error("Invalid progressive bet wager limits");

    for (const auto& [name, ladder] : ladders)
    {
        // Key is a kind name, optionally followed by a number
        std::string base = name;
        while (!base.empty() && std::isdigit(static_cast<unsigned char>(base.back())))
            base.pop_back();
        if (EnumProgressiveKind::fromString(base) == ProgressiveKind::Invalid)
            throw std::runtime_error("Unknown progressive bet in ladders: " + name);
        const std::string why = ladder.problems();
        if (!why.empty())
            throw std::runtime_error("Progressive ladder " + name + ": " + why);
    }
}

//----------------------------------------------------------------
