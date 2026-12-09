//----------------------------------------------------------------
//
// File: TableManifest.cpp
//
//----------------------------------------------------------------

#include <controller/core/TableManifest.h>
#include <controller/configuration/FormatVersion.h>
#include <controller/configuration/ConfigManager.h>
#include <controller/core/Globals.h>
#include <gen/ErrorPass.h>
#include <gen/FileUtils.h>
#include <fstream>

using namespace Ctrl;

//----------------------------------------------------------------

const TableManifest::TableList&
TableManifest::getTableList() const
{
    return tables_;
}

//----------------------------------------------------------------

void
TableManifest::loadFromFile()
{
    std::string dir = Gbl::pConfigMgr->getString(
        Ctrl::ConfigManager::KeyDirsUsrTables).value();

    namespace fs = std::filesystem;
    fs::path path = fs::path(dir) / ("tables.yaml");

    try
    {
        std::ifstream fin = Gen::FileUtils::openOrThrow(path);
        YAML::Node root = YAML::Load(fin);
        FormatVersion::check(root, "tables.yaml");
        fromYAML(root["tables"]);
    }
    catch (const std::runtime_error& e)
    {
        std::string diag("TableManifest::loadFromFile(): \"" + path.string() + "\"; ");
        throw std::runtime_error(diag + e.what());
    }
}

//-----------------------------------------------------------------

void
TableManifest::fromYAML(const YAML::Node& node)
{
    tables_.clear();

    if (!node || !node.IsSequence())
    {
        throw std::runtime_error("TableManifest::fromYAML(): expected a sequence node");
    }

    for (const auto& tableNode : node)
    {
        TableDescription desc;
        desc.fromYAML(tableNode);
        tables_.emplace_back(std::move(desc));
    }
}

//-----------------------------------------------------------------

void
TableManifest::TableDescription::fromYAML(const YAML::Node& node)
{
    tableId          = node["tableId"].as<Craps::TableId>();
    tableName        = node["tableName"].as<std::string>();
    shortDescription = node["shortDescription"].as<std::string>();
    fullDescription  = node["fullDescription"].as<std::string>();
    fileName         = node["fileName"].as<std::string>();
}

//-----------------------------------------------------------------

YAML::Node
TableManifest::TableDescription::toYAML() const
{
    YAML::Node node;
    node["tableId"]          = tableId;
    node["tableName"]        = tableName;
    node["shortDescription"] = shortDescription;
    node["fullDescription"]  = fullDescription;
    node["fileName"]         = fileName;
    return node;
}

//-----------------------------------------------------------------

std::string
TableManifest::getFileName(const Craps::TableId& tableId) const
{
    for (const auto& t : tables_)
    {
        if (t.tableId == tableId)
        {
            return t.fileName;
        }
    }
    return "";
}

//-----------------------------------------------------------------

Craps::TableId
TableManifest::getTableId(const std::string& fileName) const
{
    for (const auto& t : tables_)
    {
        if (t.fileName == fileName)
        {
            return t.tableId;
        }
    }
    return "";
}

//-----------------------------------------------------------------
