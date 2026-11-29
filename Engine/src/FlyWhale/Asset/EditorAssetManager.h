#pragma once

#include "AssetManagerBase.h"
#include "AssetMetadata.h"
#include <unordered_map>

namespace FlyWhale
{

    using AssetRegistry = std::unordered_map<AssetHandle, AssetMetadata>;
    using AssetMap =      std::unordered_map<AssetHandle, Ref<Asset>>;

    class EditorAssetManager : public AssetManagerBase
    {
    public:
        virtual Ref<Asset> GetAsset(AssetHandle handle) override;
        virtual bool IsAssetHandleValid(AssetHandle handle) const override;
        virtual bool IsAssetLoaded(AssetHandle handle) const override;
        virtual AssetType GetAssetType(AssetHandle handle) const override;

        // Registers a virtual path (e.g., "assets://textures/Checkerboard.png") and returns its UUID.
        // If already registered, returns the existing UUID.
        AssetHandle ImportAsset(const std::string& virtualPath);

        const AssetMetadata& GetMetadata(AssetHandle handle) const;
        const AssetRegistry& GetAssetRegistry() const { return m_AssetRegistry; }

        void UnloadAsset(AssetHandle handle);
        
    private:
        AssetRegistry m_AssetRegistry; // All known assets (UUID -> Metadata)
        AssetMap m_LoadedAssets;       // Currently loaded in RAM/VRAM (UUID -> Ref<Asset>)
    };
}