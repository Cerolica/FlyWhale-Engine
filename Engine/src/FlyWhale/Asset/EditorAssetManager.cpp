#include "fwpch.h"
#include "EditorAssetManager.h"
#include "AssetImporter.h"
#include "FlyWhale/Core/VFS.h"

namespace FlyWhale
{
    static AssetMetadata s_NullMetadata;

    bool EditorAssetManager::IsAssetHandleValid(AssetHandle handle) const 
    {
        return handle != UUID(0) && m_AssetRegistry.find(handle) != m_AssetRegistry.end();
    }

    bool EditorAssetManager::IsAssetLoaded(AssetHandle handle) const 
    {
        return m_LoadedAssets.find(handle) != m_LoadedAssets.end();
    }

    AssetType EditorAssetManager::GetAssetType(AssetHandle handle) const 
    {
        if (!IsAssetHandleValid(handle))
            return AssetType::None;
        return m_AssetRegistry.at(handle).Type;
    }

    const AssetMetadata& EditorAssetManager::GetMetadata(AssetHandle handle) const
    {
        auto it = m_AssetRegistry.find(handle);
        if (it == m_AssetRegistry.end())
            return s_NullMetadata;
        return it->second;
    }

    AssetHandle EditorAssetManager::ImportAsset(const std::string& virtualPath)
    {
        // Check if already registered
        for (const auto& [handle, metadata] : m_AssetRegistry)
        {
            if (metadata.VirtualPath == virtualPath)
                return handle;
        }

        std::filesystem::path resolved = VFS::ResolvePath(virtualPath);
        AssetType type = Utils::AssetTypeFromExtension(resolved.extension().string());
        if (type == AssetType::None)
        {
            FW_CORE_WARN("EditorAssetManager: Unsupported asset extension for '{0}'", virtualPath);
            return 0;
        }

        AssetMetadata metadata;
        metadata.Type = type;
        metadata.VirtualPath = virtualPath;

        AssetHandle handle;
        m_AssetRegistry[handle] = metadata;
        return handle;
    }

    Ref<Asset> EditorAssetManager::GetAsset(AssetHandle handle) 
    {
        if (!IsAssetHandleValid(handle))
            return nullptr;
        
        if (IsAssetLoaded(handle))
            return m_LoadedAssets.at(handle);
        
        const AssetMetadata& metadata = m_AssetRegistry.at(handle);
        Ref<Asset> asset = AssetImporter::ImportAsset(handle, metadata);
        if (!asset)
        {
            FW_CORE_ERROR("EditorAssetManager: Failed to load asset '{0}'", metadata.VirtualPath);
            return nullptr;
        }

        m_LoadedAssets[handle] = asset;
        return asset;
    }

    void EditorAssetManager::UnloadAsset(AssetHandle handle)
    {
        m_LoadedAssets.erase(handle);
    }

    

}