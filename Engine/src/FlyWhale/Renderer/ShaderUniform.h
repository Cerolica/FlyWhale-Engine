#pragma once
#include <string>
#include <unordered_map>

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
        uint32_t Size = 0;
        uint32_t Offset = 0;
    };

    enum class ShaderResourceType
    {
        None = 0,
        UniformBuffer,
        UniformBufferDynamic, // For ring-buffered per-draw data (glBindBufferRange / VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC)
        StorageBuffer,
        Texture2D,
        TextureCube,
        Sampler
    };

    struct ShaderBuffer
    {
        std::string Name;
        uint32_t Set = 0; // 0 = Global, 1 = Pass, 2 = Material, 3 = Draw
        uint32_t Size = 0;
        uint32_t Binding = 0;
        std::unordered_map<std::string, ShaderUniform> Uniforms;
    };

    struct ShaderResourceDeclaration
    {
        std::string Name;
        ShaderResourceType Type = ShaderResourceType::None;
        uint32_t Set = 0;
        uint32_t Binding = 0;
        uint32_t Count = 1; // > 1 for texture arrays
    };
}