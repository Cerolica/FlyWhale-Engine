#pragma once

#include "FlyWhale/Core/UUID.h"
#include <string_view>
#include <string>

namespace FlyWhale
{

    using AssetHandle = UUID;

    enum class AssetType : uint16_t
    {
        None = 0,
        Scene,
        Texture2D,
        Shader,
        Material,
        Mesh,
        Font
    };

    namespace Utils
    {

        inline std::string_view AssetTypeToString (AssetType type)
        {
            switch (type)
            {
                case AssetType::Scene:     return "Scene";
                case AssetType::Texture2D: return "Texture2D";
                case AssetType::Shader:    return "Shader";
                case AssetType::Material:  return "Material";
                case AssetType::Mesh:      return "Mesh";
                case AssetType::Font:      return "Font";
                default:                   return "None";
            }
        }

        inline AssetType AssetTypeFromExtension(const std::string& ext)
        {
            if (ext == ".png" || ext == ".jpg" || ext == ".jpeg") return AssetType::Texture2D;
            if (ext == ".glsl" || ext == ".slang")                return AssetType::Shader;
            if (ext == ".fwscene")                                return AssetType::Scene;
            if (ext == ".ttf" || ext == ".otf")                   return AssetType::Font;
            return AssetType::None;
        }
    }

    class Asset
    {
    public:
        AssetHandle Handle = 0;

        virtual ~Asset() = default;
        virtual AssetType GetType() const = 0;
    };
}