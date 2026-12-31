#pragma once
#include "Oven/Core/UUID.h"
#include <filesystem>
namespace Oven
{
class Asset
{
private:
    friend class AssetManager;
    UUID m_ID = 0;

public:
    UUID GetUUID() { return m_ID; }
    virtual ~Asset() = default;
};
} // namespace Oven