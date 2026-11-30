#pragma once

#include "FlyWhale/Core/Core.h"
#include "FlyWhale/Renderer/UniformBuffer.h"
#include "FlyWhale/Renderer/Texture.h"

#include <vector>

namespace FlyWhale
{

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

    enum class ShaderStage : uint32_t
    {
        None     = 0,
        Vertex   = 1 << 0,
        Fragment = 1 << 1,
        Compute  = 1 << 2,
        All      = Vertex | Fragment | Compute
    };

    struct ShaderResourceBinding
    {
        uint32_t Binding = 0;
        ShaderResourceType Type = ShaderResourceType::None;
        ShaderStage Stages = ShaderStage::All;
        uint32_t Count = 1;
    };

    struct ShaderResourceSetLayoutSpecification
    {
        uint32_t SetIndex = 0;
        std::vector<ShaderResourceBinding> Bindings;
    };

    class ShaderResourceSetLayout
    {
    public:
        virtual ~ShaderResourceSetLayout() = default;
        virtual const ShaderResourceSetLayoutSpecification& GetSpecification() const = 0;

        static Ref<ShaderResourceSetLayout> Create(const ShaderResourceSetLayoutSpecification& spec);
    };

    class ShaderResourceSet
    {
    public:
        virtual ~ShaderResourceSet() = default;

        // Attach resources to specific binding slots in this set
        virtual void SetUniformBuffer(uint32_t binding, 
                                      const Ref<UniformBuffer>& buffer) = 0;
        virtual void SetUniformBufferRange(uint32_t binding, 
                                           const Ref<UniformBuffer>& buffer,
                                           uint32_t offset = 0, 
                                           uint32_t size = 0) = 0;
        virtual void SetTexture(uint32_t binding, const Ref<Texture2D>& texture) = 0;

        // Commits pending writes (maps to vkUpdateDescriptorSets in Vulkan; no-op or validation in OpenGL)
        virtual void Bake() = 0;

        virtual void Bind(uint32_t setIndex) const = 0;
        virtual const Ref<ShaderResourceSetLayout>& GetLayout() const = 0;

        static Ref<ShaderResourceSet> Create(const Ref<ShaderResourceSetLayout>& layout);
    };
}