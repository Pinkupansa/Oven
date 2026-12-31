#pragma once
#include "Oven/Core/UUID.h"
#include "Oven/Scene/Asset.h"
#include "Oven/Core/Core.h"
#include <unordered_map>
#include <filesystem>

#define OVEN_META_FILE_EXTENSION ".meta"
namespace Oven
{

class AssetManager
{
private:
    static std::unordered_map<UUID, std::filesystem::path> s_PathRegistry;
    static std::unordered_map<UUID, Ref<Asset>> s_LoadedAssets;

public:
    static UUID
    ImportAsset(const std::filesystem::path& path); // creates meta file if nonexistent, and adds it to s_PathRegistry
    static void ScanAssets(
        std::filesystem::path& directory
    ); // finds all meta files in directory and adds asset paths to s_PathRegistry
    template <typename T>
        requires std::is_base_of_v<Asset, T>
    static Ref<T> GetAsset(UUID uuid)
    {
        if (auto it = s_LoadedAssets.find(uuid); it != s_LoadedAssets.end())
        {
            Ref<T> asset = std::dynamic_pointer_cast<T>(it->second);
            if (!asset)
                OVEN_CORE_ERROR("Asset {0} does not have the requested type", (uint64_t)uuid);
            return asset;
        }

        auto path = s_PathRegistry.find(uuid);
        if (path == s_PathRegistry.end())
        {
            OVEN_CORE_ERROR("Asset UUID {0} does not exist in registry !", (uint64_t)uuid);
            return nullptr;
        }

        Ref<T> asset = T::Create(path->second.string());
        if (!asset)
            return nullptr; // Create already logged the error

        s_LoadedAssets[uuid] = asset;
        asset->m_ID = uuid;
        return asset;
    }
};
} // namespace Oven