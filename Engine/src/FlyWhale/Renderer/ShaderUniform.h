#pragma once
#include <string>
#include <unordered_map>

#include "FlyWhale/Renderer/ShaderBindingRules.h"
#include "FlyWhale/Renderer/ShaderResourceSet.h" // For ShaderResourceType & ShaderStage

namespace FlyWhale
{

    enum class ShaderUniformType
    {
        None = 0,
        Bool,
        Int,
        UInt,
        Float,
        Vec2,
        Vec3,
        Vec4,
        Mat3,
        Mat4
    };

    struct ShaderUniform
    {
        std::string Name;
        ShaderUniformType Type = ShaderUniformType::None;
        uint32_t Offset        = 0;
        uint32_t Size          = 0; // Total byte size in std140 (48 for mat3, stride*count for arrays)
        uint32_t ArraySize     = 1;
        uint32_t ArrayStride   = 0;
        uint32_t MatrixStride  = 0; // 16 for std140 mat3/mat4
    };

    struct ShaderBuffer
    {
        std::string Name;
        uint32_t Set     = ShaderBindingRules::ToIndex(DescriptorSet::Global);
        uint32_t Binding = InvalidBinding;
        uint32_t Size    = 0;
        ShaderStage Stage = ShaderStage::All;
        std::unordered_map<std::string, ShaderUniform> Uniforms;

        bool IsValid() const { return Binding != InvalidBinding && Size > 0; }
    };

    struct ShaderResourceDeclaration
    {
        std::string Name;
        uint32_t Set     = ShaderBindingRules::ToIndex(DescriptorSet::Material);
        uint32_t Binding = InvalidBinding;
        uint32_t Count   = 1; // > 1 for texture arrays
        ShaderResourceType Type = ShaderResourceType::Texture2D;
        ShaderStage Stage       = ShaderStage::Fragment;

        bool IsValid() const { return Binding != InvalidBinding && Count > 0; }
    };
}