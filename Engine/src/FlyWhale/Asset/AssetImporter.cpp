#include "fwpch.h"
#include "AssetImporter.h"

#include "FlyWhale/Core/VFS.h"
#include "FlyWhale/Renderer/Texture.h"

namespace FlyWhale
{

    static Ref<Asset> LoadTexture2D(AssetHandle handle, const AssetMetadata& metadata)
    {
        std::filesystem::path physicalPath = VFS::ResolvePath(metadata.VirtualPath);
        Ref<Texture2D> texture = Texture2D::Create(physicalPath.string());
        if (texture)
            texture->Handle = handle;
        return texture;
    }

    using AssetImportFunction = std::function<Ref<Asset>(AssetHandle, const AssetMetadata&)>;
    static std::unordered_map<AssetType, AssetImportFunction> s_AssetImportFunctions = {
        { AssetType::Texture2D, LoadTexture2D }
        // TODO: add other asset type
    };

    Ref<Asset> AssetImporter::ImportAsset(AssetHandle handle, const AssetMetadata& metadata)
    {
        auto it = s_AssetImportFunctions.find(metadata.Type);
        if (it == s_AssetImportFunctions.end())
        {
            FW_CORE_ERROR("No importer available for asset type: {0}", Utils::AssetTypeToString(metadata.Type));
            return nullptr;
        }

        return it->second(handle, metadata);
    }
}