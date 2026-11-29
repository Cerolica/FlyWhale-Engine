#pragma once

#include "AssetManagerBase.h"

namespace FlyWhale
{

    class AssetManager
    {
    public:
        static void SetActive(const Ref<AssetManagerBase>& manager) { s_ActiveManager = manager; }
        static Ref<AssetManagerBase> GetActive() { return s_ActiveManager; }

        template<typename T>
        static Ref<T> GetAsset(AssetHandle handle)
        {
            static_assert(std::is_base_of_v<Asset, T>, "T must derive from Asset");
            if (!s_ActiveManager || handle == UUID(0))
                return nullptr;
            
            Ref<Asset> asset = s_ActiveManager->GetAsset(handle);
            if (!asset || asset->GetType() != T::GetStaticType())
                return nullptr;
            
            return std::static_pointer_cast<T>(asset);
        }

        static bool IsAssetHandleValid(AssetHandle handle)
        {
            return s_ActiveManager && s_ActiveManager->IsAssetHandleValid(handle);
        }
    private:
        inline static Ref<AssetManagerBase> s_ActiveManager = nullptr;
    };
}