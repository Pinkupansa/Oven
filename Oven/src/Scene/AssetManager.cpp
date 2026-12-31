#include "Oven/Scene/AssetManager.h"
#include <fstream>
#include <yaml-cpp/yaml.h>
namespace Oven
{
std::unordered_map<UUID, std::filesystem::path> AssetManager::s_PathRegistry;
std::unordered_map<UUID, Ref<Asset>> AssetManager::s_LoadedAssets;

static void WriteMeta(const std::filesystem::path& metaFile, UUID uuid)
{
    YAML::Emitter out;
    out << YAML::BeginMap;
    out << YAML::Key << "UUID" << YAML::Value << (uint64_t)uuid;
    out << YAML::EndMap;

    std::ofstream(metaFile) << out.c_str();
}

static UUID ReadMeta(const std::filesystem::path& metaFile)
{
    const YAML::Node meta = YAML::LoadFile(metaFile.string());
    return meta["UUID"].as<uint64_t>();
}

UUID AssetManager::ImportAsset(const std::filesystem::path& path)
{
    std::filesystem::path metaFile = path.parent_path() / path.filename();
    metaFile += OVEN_META_FILE_EXTENSION;

    UUID uuid; // random
    if (std::filesystem::exists(metaFile))
        uuid = ReadMeta(metaFile);
    else
        WriteMeta(metaFile, uuid);

    s_PathRegistry[uuid] = path;
    return uuid;
}

static bool IsAssetFile(const std::filesystem::path& path)
{ return path.extension() != OVEN_META_FILE_EXTENSION && !path.filename().string().starts_with('.'); }

void AssetManager::ScanAssets(std::filesystem::path& directory)
{
    for (const auto& entry : std::filesystem::recursive_directory_iterator(directory))
    {
        if (entry.is_regular_file() && IsAssetFile(entry.path()))
            ImportAsset(entry.path());
    }
}

} // namespace Oven
