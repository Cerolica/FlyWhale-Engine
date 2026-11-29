#pragma once

#include "AssetMetadata.h"
#include "FlyWhale/Core/Core.h"

namespace FlyWhale
{

    class AssetImporter
    {
    public:
        static Ref<Asset> ImportAsset(AssetHandle handle, const AssetMetadata& metadata);
    };
}