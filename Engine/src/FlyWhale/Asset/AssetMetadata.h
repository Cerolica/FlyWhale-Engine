#pragma once
#include "Asset.h"
#include <string>

namespace FlyWhale
{

    struct AssetMetadata
    {
        AssetType Type = AssetType::None;
        std::string VirtualPath; // e.g., "assets://textures/Checkerboard.png"

        operator bool() const { return Type != AssetType::None; }
    };
}