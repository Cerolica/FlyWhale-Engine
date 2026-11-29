#pragma once
#include "FlyWhale/Renderer/ShaderResourceSet.h"

namespace FlyWhale
{

    class OpenGLShaderResourceSetLayout : public ShaderResourceSetLayout
    {
    public:
        explicit OpenGLShaderResourceSetLayout(const ShaderResourceSetLayoutSpecification& spec)
            : m_Specification(spec) {}

        const ShaderResourceSetLayoutSpecification& GetSpecification() const override { return m_Specification; }
    private:
        ShaderResourceSetLayoutSpecification m_Specification;
    };

    class OpenGLShaderResourceSet : public ShaderResourceSet
    {
    public:
        explicit OpenGLShaderResourceSet(const Ref<ShaderResourceSetLayout>& layout);

        // Attach resources to specific binding slots in this set
        void SetUniformBuffer(uint32_t binding, const Ref<UniformBuffer>& buffer) override;
        void SetUniformBufferRange(uint32_t binding, 
                                   const Ref<UniformBuffer>& buffer,
                                   uint32_t offset = 0, 
                                   uint32_t size = 0) override;
        void SetTexture(uint32_t binding, const Ref<Texture2D>& texture) override;

        // Commits pending writes (maps to vkUpdateDescriptorSets in Vulkan; no-op or validation in OpenGL)
        void Bake() override;

        void Bind(uint32_t setIndex) const override;
        const Ref<ShaderResourceSetLayout>& GetLayout() const override;
    private:
        struct UBOEntry
        {
            Ref<UniformBuffer>Buffer;
            uint32_t Offset = 0;
            uint32_t Size = 0;
            bool UseRange = false;
        };

        Ref<ShaderResourceSetLayout> m_Layout;
        std::unordered_map<uint32_t, UBOEntry> m_UniformBuffers;
        std::unordered_map<uint32_t, Ref<Texture>> m_Textures;
    };
}