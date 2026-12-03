#pragma once

#include <cstdint>

namespace FlyWhale
{

    // Frequency-ordered descriptor set layout (shared across Slang, OpenGL, Vulkan, DX12)
    enum class DescriptorSet : uint32_t
    {
        Global   = 0, // Per-frame / per-view: Camera, Time, IBL Environment
        Pass     = 1, // Per-render-pass: Lights, Shadow Maps, G-Buffer Inputs
        Material = 2, // Per-material: MaterialParams UBO + Surface Textures
        Object   = 3, // Per-draw / per-batch: Transforms, Skinning, Instance Data

        Count
    };

    inline constexpr uint32_t InvalidBinding = (std::numeric_limits<uint32_t>::max)();
    inline constexpr uint32_t InvalidSet     = (std::numeric_limits<uint32_t>::max)();
    
    namespace ShaderBindingRules
    {

        // Canonical logical bindings inside Set 2 (DescriptorSet::Material)
        namespace MaterialBindings
        {
            inline constexpr uint32_t ParametersUBO        = 0;
            inline constexpr uint32_t AlbedoMap            = 1;
            inline constexpr uint32_t NormalMap            = 2;
            inline constexpr uint32_t MetallicRoughnessMap = 3;
            inline constexpr uint32_t AOMap                = 4;
            inline constexpr uint32_t EmissiveMap          = 5;
            inline constexpr uint32_t CustomTextureStart   = 6;
        }

        // Legacy OpenGL 4.5 GLSL flat binding ranges (used ONLY when shaders lack explicit set metadata)
        namespace LegacyGLSL
        {
            // UBO flat binding ranges (GL_UNIFORM_BUFFER)
            inline constexpr uint32_t GlobalUBOBegin   = 0;
            inline constexpr uint32_t GlobalUBOEnd     = 3;
            inline constexpr uint32_t PassUBOBegin     = 4;
            inline constexpr uint32_t PassUBOEnd       = 7;
            inline constexpr uint32_t MaterialUBOBegin = 8;
            inline constexpr uint32_t MaterialUBOEnd   = 11;
            inline constexpr uint32_t ObjectUBOBegin   = 12;
            inline constexpr uint32_t ObjectUBOEnd     = 15;

            // Texture unit flat binding ranges (GL_TEXTURE0..31)
            inline constexpr uint32_t GlobalTexBegin   = 0;
            inline constexpr uint32_t GlobalTexEnd     = 3;
            inline constexpr uint32_t PassTexBegin     = 4;
            inline constexpr uint32_t PassTexEnd       = 7;
            inline constexpr uint32_t MaterialTexBegin = 8;
            inline constexpr uint32_t MaterialTexEnd   = 31;
        }

        constexpr uint32_t ToIndex(DescriptorSet set)
        {
            return static_cast<uint32_t>(set);
        }

        constexpr DescriptorSet InferSetFromLegacyUBOBinding(uint32_t binding)
        {
            if (binding <= LegacyGLSL::GlobalUBOEnd)   return DescriptorSet::Global;
            if (binding <= LegacyGLSL::PassUBOEnd)     return DescriptorSet::Pass;
            if (binding <= LegacyGLSL::MaterialUBOEnd) return DescriptorSet::Material;
            return DescriptorSet::Object;
        }

        constexpr DescriptorSet InferSetFromLegacyTextureBinding(uint32_t binding)
        {
            if (binding <= LegacyGLSL::GlobalTexEnd) return DescriptorSet::Global;
            if (binding <= LegacyGLSL::PassTexEnd)   return DescriptorSet::Pass;
            return DescriptorSet::Material;
        }
    }
}