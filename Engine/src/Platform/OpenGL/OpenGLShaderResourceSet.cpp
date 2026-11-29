#include "fwpch.h"
#include "OpenGLShaderResourceSet.h"

namespace FlyWhale
{

    OpenGLShaderResourceSet::OpenGLShaderResourceSet(const Ref<ShaderResourceSetLayout>& layout)
        : m_Layout(layout)
    {
    }

    void OpenGLShaderResourceSet::SetUniformBuffer(uint32_t binding, 
                                                   const Ref<UniformBuffer>& buffer) 
    {
        m_UniformBuffers[binding] = { buffer, 0, buffer->GetSize(), false };
    }

    void OpenGLShaderResourceSet::SetUniformBufferRange(uint32_t binding, 
                                                        const Ref<UniformBuffer>& buffer,
                                                        uint32_t offset, 
                                                        uint32_t size) 
    {
        m_UniformBuffers[binding] = { buffer, offset, size, true };
    }

    void OpenGLShaderResourceSet::SetTexture(uint32_t binding, const Ref<Texture2D>& texture) 
    {
        m_Textures[binding] = texture;
    }

    void OpenGLShaderResourceSet::Bake() 
    {
    }

    void OpenGLShaderResourceSet::Bind(uint32_t setIndex) const 
    {
        // Convention: flat OpenGL binding slot = setIndex * 8 + binding
        // (Or use `binding` directly if shaders already use globally unique bindings)
        for (const auto& [binding, entry] : m_UniformBuffers)
        {
            if (!entry.Buffer) continue;

            if (entry.UseRange)
                entry.Buffer->BindRange(binding, entry.Offset, entry.Size);
            else
                entry.Buffer->Bind(binding);
        }

        for (const auto& [binding, texture] : m_Textures)
        {
            texture->Bind(binding);
        }
    }

    const Ref<ShaderResourceSetLayout>& OpenGLShaderResourceSet::GetLayout() const 
    {
        return m_Layout;
    }

}