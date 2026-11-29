#include "fwpch.h"
#include "OpenGLMaterial.h"

namespace FlyWhale
{

    OpenGLMaterial::OpenGLMaterial(const Ref<Shader>& shader, const std::string& name)
        : m_Shader(shader), m_Name(name) 
    {
        AllocateStorage();
    }

    OpenGLMaterial::~OpenGLMaterial()
    {
        m_UniformStorageBuffer.Release();
    }

    void OpenGLMaterial::Invalidate()
    {
        // Called if the shader is hot-reloaded at runtime
        m_UniformStorageBuffer.Release();
        AllocateStorage();
        m_Dirty = true;
    }

    void OpenGLMaterial::Bind()
    {
        // Upload CPU buffer to GPU UBO only if modified
        if (m_UniformBuffer && m_Dirty)
        {
            m_UniformBuffer->SetData(m_UniformStorageBuffer.Data, m_UniformStorageBuffer.Size);
            m_Dirty = false;
        }

        if (m_ResourceSet)
        {
            if (m_ResourceSetDirty)
            {
                m_ResourceSet->Bake();
                m_ResourceSetDirty = false;
            }

            // Set 2 = Material
            m_ResourceSet->Bind(2);
        }
    }

    void OpenGLMaterial::Set(const std::string& name, const Ref<Texture2D>& texture)
    {
        const auto* decl =  FindResourceDeclaration(name);
        FW_CORE_ASSERT(decl, "Could not find texture resource in material shader!");
        if (!decl) return;

        m_Textures[decl->Binding] = texture;
        if (m_ResourceSet)
        {
            m_ResourceSet->SetTexture(decl->Binding, texture);
            m_ResourceSetDirty = true;
        }
    }

    void OpenGLMaterial::Set(const std::string& name, const Ref<Texture2D>& texture, uint32_t arrayIndex)
    {
        const auto* decl = FindResourceDeclaration(name);
        if (!decl)
        {
            FW_CORE_WARN("Material '{0}': Could not find texture array '{1}'", m_Name, name);
            return;
        }

        FW_CORE_ASSERT(arrayIndex < decl->Count, "Texture array index out of bounds!");
        uint32_t slot = decl->Binding + arrayIndex;
        m_Textures[slot] = texture;

        if (m_ResourceSet)
        {
            m_ResourceSet->SetTexture(slot, texture);
            m_ResourceSetDirty = true;
        }
    }

    Ref<Texture2D> OpenGLMaterial::GetTexture2D(const std::string& name)
    {
        const auto* decl = FindResourceDeclaration(name);
        if (!decl)
        {
            FW_CORE_WARN("Material '{0}': Could not find texture resource '{1}'", m_Name, name);
            return nullptr;
        }

        auto it = m_Textures.find(decl->Binding);
        if (it != m_Textures.end())
            return it->second;

        return nullptr;
    }

    void OpenGLMaterial::AllocateStorage()
    {
        ShaderResourceSetLayoutSpecification layoutSpec;
        layoutSpec.SetIndex = 2; // Set 1 = Material

        // Reflect material UBO (skip binding 0 / "Camera")
        const auto& shaderBuffers = m_Shader->GetShaderBuffers();
        for (const auto& [name, buffer] : shaderBuffers)
        {
            if (buffer.Binding == 0  || name == "Camera")
                continue;
        
            m_UniformStorageBuffer.Allocate(buffer.Size);
            m_UniformStorageBuffer.ZeroInitialize();
            m_MaterialUBOBinding = buffer.Binding; // example: binding = 1
            m_UniformBuffer = UniformBuffer::Create(buffer.Size);

            layoutSpec.Bindings.push_back({
                buffer.Binding,
                ShaderResourceType::UniformBuffer,
                ShaderStage::All,
                1
            });
            break;
        }
        
        // Reflect material textures
        for (const auto& [name, resource] : m_Shader->GetResources())
        {
            layoutSpec.Bindings.push_back({
                resource.Binding,
                ShaderResourceType::Texture2D,
                ShaderStage::Fragment,
                resource.Count
            });
        }
        
        // Create layout & resource set
        m_ResourceSetLayout = ShaderResourceSetLayout::Create(layoutSpec);
        m_ResourceSet = ShaderResourceSet::Create(m_ResourceSetLayout);

        if (m_UniformBuffer)
            m_ResourceSet->SetUniformBuffer(m_MaterialUBOBinding, m_UniformBuffer);
        
        m_ResourceSet->Bake();
        m_ResourceSetDirty = false;
    }

    const ShaderUniform* OpenGLMaterial::FindUniformDeclaration(const std::string& name)
    {
        const auto& shaderBuffers = m_Shader->GetShaderBuffers();
        if (shaderBuffers.empty())
            return nullptr;

        size_t dotPos = name.find('.');
        if (dotPos != std::string::npos)
        {
            // Qualified lookup: "BufferName.UniformName"
            std::string bufferName = name.substr(0, dotPos);
            std::string uniformName = name.substr(dotPos + 1);

            auto bufIt = shaderBuffers.find(bufferName);
            if (bufIt != shaderBuffers.end())
            {
                auto uniIt = bufIt->second.Uniforms.find(uniformName);
                if (uniIt != bufIt->second.Uniforms.end())
                    return &uniIt->second;
            }
            return nullptr;
        }

        // Unqualified lookup: search all buffers
        for (const auto& [bufferName, buffer] : shaderBuffers)
        {
            if (buffer.Binding == 0 || bufferName == "Camera")
                continue;

            auto uniIt = buffer.Uniforms.find(name);
            if (uniIt != buffer.Uniforms.end())
                return &uniIt->second;
        }

        return nullptr;
    }

    const ShaderResourceDeclaration* OpenGLMaterial::FindResourceDeclaration(const std::string& name)
    {
        const auto& resources = m_Shader->GetResources();
        auto it = resources.find(name);
        if (it != resources.end())
            return &it->second;

        return nullptr;
    }


}