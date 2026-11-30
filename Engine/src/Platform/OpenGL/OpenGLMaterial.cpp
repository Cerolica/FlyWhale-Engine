#include "fwpch.h"
#include "OpenGLMaterial.h"

namespace FlyWhale
{

    OpenGLMaterial::OpenGLMaterial(const Ref<Shader>& shader, const std::string& name)
        : m_Shader(shader)
        , m_Name(name.empty() && shader ? (shader->GetName() + " Material") : name) 
    {
        FW_CORE_ASSERT(m_Shader != nullptr, "OpenGLMaterial requires a valid Shader!");
        if (m_Shader)
            AllocateStorage();
    }

    OpenGLMaterial::~OpenGLMaterial()
    {
        m_UniformStorageBuffer.Release();
    }

    void OpenGLMaterial::Invalidate()
    {
        if (!m_Shader)
            return;

        // Preserve previous CPU uniform data, layout metadata, and name-keyed textures
        Buffer oldStorage = m_UniformStorageBuffer;
        m_UniformStorageBuffer = Buffer(); // Detach ownership so AllocateStorage() won't free oldStorage

        ShaderBuffer oldUBOLayout = m_MaterialUBO;
        auto oldTextures = std::move(m_Textures);
        m_Textures.clear();

        // Rebuild UBO, layout, and resource set from the reloaded shader's Set 2 reflection
        AllocateStorage();

        // Migrate matching uniforms by name, type, and byte size into the new std140 layout
        if (oldStorage.Data && m_UniformStorageBuffer.Data)
        {
            for (const auto& [uniName, newUni] : m_MaterialUBO.Uniforms)
            {
                auto oldIt = oldUBOLayout.Uniforms.find(uniName);
                if (oldIt == oldUBOLayout.Uniforms.end())
                    continue;
                
                const ShaderUniform& oldUni = oldIt->second;
                if (oldUni.Type == newUni.Type &&
                    oldUni.Size == newUni.Size &&
                    oldUni.Offset + oldUni.Size <= oldStorage.Size &&
                    newUni.Offset + newUni.Size <= m_UniformStorageBuffer.Size)
                {
                    std::memcpy(
                        m_UniformStorageBuffer.Data + newUni.Offset,
                        oldStorage.Data + oldUni.Offset,
                        newUni.Size
                    );
                }
            }
        }
        oldStorage.Release();

        // Re-bind previously assigned textures to their (possibly shifted) new binding slots
        for (const auto& [resName, newRes] : m_MaterialResources)
        {
            auto oldTexIt = oldTextures.find(resName);
            if  (oldTexIt == oldTextures.end())
                continue;
            
            const auto& oldSlots = oldTexIt->second;
            const uint32_t copyCount = std::min(static_cast<uint32_t>(oldSlots.size()), newRes.Count);

            auto& newSlots = m_Textures[resName];
            for (uint32_t i = 0; i < copyCount; ++i)
            {
                if (!oldSlots[i])
                    continue;

                newSlots[i] = oldSlots[i];
                if (m_ResourceSet)
                    m_ResourceSet->SetTexture(newRes.Binding + i, oldSlots[i]);
            }
        }

        m_Dirty = true;
        m_ResourceSetDirty = true;
    }

    void OpenGLMaterial::Bind()
    {
        // Upload CPU buffer to GPU UBO only if modified
        if (m_UniformBuffer && m_Dirty && m_UniformStorageBuffer.Data)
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

            m_ResourceSet->Bind(ShaderBindingRules::ToIndex(DescriptorSet::Material));
        }
    }

    void OpenGLMaterial::Set(const std::string& name, bool value)
    {
        const auto* decl = FindUniformDeclaration(name);
        if (!decl)
        {
            FW_CORE_WARN("Material '{0}': Uniform '{1}' not found in Set 2 of shader '{2}'",
                m_Name, name, m_Shader->GetName());
            return;
        }

        FW_CORE_ASSERT(decl->Type == ShaderUniformType::Bool,
            "Material '{0}': Uniform '{1}' is not a bool!", m_Name, name);
        if (decl->Type != ShaderUniformType::Bool || decl->Offset + sizeof(uint32_t) > m_UniformStorageBuffer.Size)
            return;
        
        // std140 stores GLSL bool as a 4-byte unsigned integer (0 or 1)
        const uint32_t gpuBool = value ? 1u : 0u;
        m_UniformStorageBuffer.Write(reinterpret_cast<const uint8_t*>(&gpuBool), sizeof(uint32_t), decl->Offset);
        m_Dirty = true;
    }

    void OpenGLMaterial::Set(const std::string& name, const Matrix3& value)
    {
        const auto* decl = FindUniformDeclaration(name);
        if (!decl)
        {
            FW_CORE_WARN("Material '{0}': Uniform '{1}' not found in Set 2 of shader '{2}'",
                m_Name, name, m_Shader->GetName());
            return;
        }

        FW_CORE_ASSERT(decl->Type == ShaderUniformType::Mat3,
            "Material '{0}': Uniform '{1}' is not a mat3!", m_Name, name);
        if (decl->Type != ShaderUniformType::Mat3)
            return;

        // std140 aligns each column of a mat3 to 16 bytes (vec4 stride)
        const uint32_t stride = decl->MatrixStride > 0 ? decl->MatrixStride : 16u;
        const uint32_t requiredEnd = decl->Offset + 2u * stride + sizeof(Vector3);
        FW_CORE_ASSERT(requiredEnd <= m_UniformStorageBuffer.Size,
            "Material '{0}': mat3 uniform '{1}' write out of bounds!", m_Name, name);
        if (requiredEnd > m_UniformStorageBuffer.Size)
            return;

        for (uint32_t col = 0; col < 3; ++col)
        {
            m_UniformStorageBuffer.Write(
                reinterpret_cast<const uint8_t*>(&value[col]),
                sizeof(Vector3),
                decl->Offset + col * stride
            );
        }

        m_Dirty = true;
    }

    bool OpenGLMaterial::TryGetBool(const std::string& name, bool& outValue) const
    {
        const auto* decl = FindUniformDeclaration(name);
        if (!decl || decl->Type != ShaderUniformType::Bool ||
            decl->Offset + sizeof(uint32_t) > m_UniformStorageBuffer.Size)
        {
            return false;
        }

        outValue = (m_UniformStorageBuffer.Read<uint32_t>(decl->Offset) != 0u);
        return true;
    }

    void OpenGLMaterial::Set(const std::string& name, const Ref<Texture2D>& texture)
    {
        Set(name, texture, 0);
    }

    void OpenGLMaterial::Set(const std::string& name, const Ref<Texture2D>& texture, uint32_t arrayIndex)
    {
        const auto* decl = FindResourceDeclaration(name);
        if (!decl)
        {
            FW_CORE_WARN("Material '{0}': Could not find texture array '{1}'", m_Name, name);
            return;
        }

        FW_CORE_ASSERT(arrayIndex < decl->Count,
            "Material '{0}': Texture '{1}' array index {2} out of bounds (count = {3})!",
            m_Name, name, arrayIndex, decl->Count);
        if (arrayIndex >= decl->Count)
            return;

        auto& slots = m_Textures[name];
        if (slots.size() < decl->Count)
            slots.resize(decl->Count);

        // Skip redundant resource set re-bakes if binding the exact same texture
        if (slots[arrayIndex] == texture)
            return;

        slots[arrayIndex] = texture;

        if (m_ResourceSet)
        {
            m_ResourceSet->SetTexture(decl->Binding + arrayIndex, texture);
            m_ResourceSetDirty = true;
        }
    }

    Ref<Texture2D> OpenGLMaterial::GetTexture2D(const std::string& name, uint32_t arrayIndex) const
    {
        auto it = m_Textures.find(name);
        if (it == m_Textures.end() || arrayIndex >= it->second.size())
            return nullptr;

        return it->second[arrayIndex];
    }

    void OpenGLMaterial::AllocateStorage()
    {
        // Clean reset so stale GPU buffers/bindings never survive shader hot-reload
        m_UniformStorageBuffer.Release();
        m_UniformBuffer.reset();
        m_ResourceSet.reset();
        m_ResourceSetLayout.reset();
        m_MaterialUBO = ShaderBuffer{};
        m_MaterialResources.clear();
        m_Textures.clear();

        constexpr uint32_t materialSetIndex = ShaderBindingRules::ToIndex(DescriptorSet::Material);

        ShaderResourceSetLayoutSpecification layoutSpec;
        layoutSpec.SetIndex = materialSetIndex;

        // 1. Reflect Set 2 Material UBO deterministically (lowest binding wins if multiple exist; warn on >1)
        const ShaderBuffer* selectedMaterialUBO = nullptr;
        for (const auto& [name, buffer] : m_Shader->GetShaderBuffers())
        {
            if (buffer.Set != materialSetIndex)
                continue;

            if (!selectedMaterialUBO)
            {
                selectedMaterialUBO = &buffer;
            }
            else
            {
                FW_CORE_WARN("Material '{0}': Shader '{1}' declares multiple UBOs in Set {2} ('{3}' and '{4}'). "
                             "Only one Material UBO per set is supported; using lowest binding.",
                    m_Name, m_Shader->GetName(), materialSetIndex, selectedMaterialUBO->Name, name);

                if (buffer.Binding < selectedMaterialUBO->Binding)
                    selectedMaterialUBO = &buffer;
            }
        }

        if (selectedMaterialUBO && selectedMaterialUBO->Size > 0)
        {
            m_MaterialUBO = *selectedMaterialUBO;
            m_UniformStorageBuffer.Allocate(m_MaterialUBO.Size);
            m_UniformStorageBuffer.ZeroInitialize();
            m_UniformBuffer = UniformBuffer::Create(m_MaterialUBO.Size);

            layoutSpec.Bindings.push_back({
                m_MaterialUBO.Binding,
                ShaderResourceType::UniformBuffer,
                m_MaterialUBO.Stage,
                1
            });
        }

        // 2. Reflect ONLY Set 2 Material Textures/Resources
        for (const auto& [name, resource] : m_Shader->GetResources())
        {
            if (resource.Set != materialSetIndex)
                continue;

            m_MaterialResources[name] = resource;
            m_Textures[name].resize(resource.Count);

            layoutSpec.Bindings.push_back({
                resource.Binding,
                resource.Type,
                resource.Stage,
                resource.Count
            });
        }

        // Sort bindings deterministically for cleaner layout hashing/caching in Vulkan/OpenGL
        std::sort(layoutSpec.Bindings.begin(), layoutSpec.Bindings.end(),
            [](const auto& a, const auto& b) { return a.Binding < b.Binding; });

        // 3. Create resource set layout & set only if the material actually owns Set 2 bindings
        if (!layoutSpec.Bindings.empty())
        {
            m_ResourceSetLayout = ShaderResourceSetLayout::Create(layoutSpec);
            m_ResourceSet = ShaderResourceSet::Create(m_ResourceSetLayout);

            if (m_UniformBuffer)
                m_ResourceSet->SetUniformBuffer(m_MaterialUBO.Binding, m_UniformBuffer);

            m_ResourceSet->Bake();
            m_ResourceSetDirty = false;
        }
        else
        {
            m_ResourceSetDirty = false;
        }

        m_Dirty = (m_UniformBuffer != nullptr);
    }

    const ShaderUniform* OpenGLMaterial::FindUniformDeclaration(const std::string& name) const
    {
        if (!m_MaterialUBO.IsValid())
            return nullptr;

        const size_t dotPos = name.find('.');
        if (dotPos != std::string::npos)
        {
            // Qualified lookup: strictly verify the prefix matches THIS material's UBO
            const std::string bufferName = name.substr(0, dotPos);
            if (bufferName != m_MaterialUBO.Name)
                return nullptr;

            const std::string uniformName = name.substr(dotPos + 1);
            auto it = m_MaterialUBO.Uniforms.find(uniformName);
            return it != m_MaterialUBO.Uniforms.end() ? &it->second : nullptr;
        }

        // Unqualified lookup: O(1) inside owned Set 2 UBO only
        auto it = m_MaterialUBO.Uniforms.find(name);
        return it != m_MaterialUBO.Uniforms.end() ? &it->second : nullptr;
    }

    const ShaderResourceDeclaration* OpenGLMaterial::FindResourceDeclaration(const std::string& name) const
    {
        auto it = m_MaterialResources.find(name);
        return it != m_MaterialResources.end() ? &it->second : nullptr;
    }


}