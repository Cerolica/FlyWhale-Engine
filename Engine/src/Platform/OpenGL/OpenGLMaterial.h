#pragma once

#include "FlyWhale/Renderer/Material.h"
#include "FlyWhale/Core/Buffer.h"
#include "FlyWhale/Renderer/UniformBuffer.h"
#include "FlyWhale/Renderer/ShaderResourceSet.h"

namespace FlyWhale
{

    class OpenGLMaterial : public Material
    {
    public:
        OpenGLMaterial(const Ref<Shader>& shader, const std::string& name = "");
        virtual ~OpenGLMaterial();

        virtual void Invalidate() override;
        virtual void Bind() override;

        virtual void Set(const std::string& name, float value) override { SetInternal(name, value); }
        virtual void Set(const std::string& name, int value) override { SetInternal(name, value); }
        virtual void Set(const std::string& name, uint32_t value) override { SetInternal(name, value); }
        virtual void Set(const std::string& name, bool value) override { SetInternal<uint32_t>(name, value ? 1u : 0u); }
        virtual void Set(const std::string& name, const Vector2& value) override { SetInternal(name, value); }
        virtual void Set(const std::string& name, const Vector3& value) override { SetInternal(name, value); }
        virtual void Set(const std::string& name, const Vector4& value) override { SetInternal(name, value); }
        virtual void Set(const std::string& name, const Matrix3& value) override { SetInternal(name, value); }
        virtual void Set(const std::string& name, const Matrix4& value) override { SetInternal(name, value); }

        virtual void Set(const std::string& name, const Ref<Texture2D>& texture) override;
        virtual void Set(const std::string& name, const Ref<Texture2D>& texture, uint32_t arrayIndex) override;

        virtual float& GetFloat(const std::string& name) override { return GetInternal<float>(name); }
        virtual Vector4& GetVector4(const std::string& name) override { return GetInternal<Vector4>(name); }
        virtual Ref<Texture2D> GetTexture2D(const std::string& name) override;

        virtual Ref<Shader> GetShader() const override { return m_Shader; }
        virtual const std::string& GetName() const override { return m_Name; }

    private:
        void AllocateStorage();
        const ShaderUniform* FindUniformDeclaration(const std::string& name);
        const ShaderResourceDeclaration* FindResourceDeclaration(const std::string& name);

        template<typename T>
        void SetInternal(const std::string& name, const T& value)
        {
            const auto* decl = FindUniformDeclaration(name);
            FW_CORE_ASSERT(decl, "Could not find uniform in material shader!");
            if (!decl) 
            {
                FW_CORE_WARN("Material '{0}': Uniform '{1}' not found in shader '{2}'",
                             m_Name, name, m_Shader->GetName());
                return;
            }

            FW_CORE_ASSERT(sizeof(T) == decl->Size,
                "Uniform size mismatch! Expected {0} bytes, got {1} bytes.", decl->Size, sizeof(T));
            FW_CORE_ASSERT(decl->Offset + sizeof(T) <= m_UniformStorageBuffer.Size,
                "Uniform write out of bounds!");

            m_UniformStorageBuffer.Write((uint8_t*)&value, sizeof(T), decl->Offset);
            m_Dirty = true;
        }

        template<typename T>
        T& GetInternal(const std::string& name)
        {
            const auto* decl = FindUniformDeclaration(name);
            FW_CORE_ASSERT(decl, "Could not find uniform '{0}' in material '{1}'!", name, m_Name);
            FW_CORE_ASSERT(sizeof(T) == decl->Size, "Uniform size mismatch!");

            // Mark dirty because the caller receives a mutable reference (e.g., for ImGui::DragFloat)
            m_Dirty = true;
            return m_UniformStorageBuffer.Read<T>(decl->Offset);
        }

    private:
        Ref<Shader> m_Shader;
        std::string m_Name;

        Buffer m_UniformStorageBuffer;
        Ref<UniformBuffer> m_UniformBuffer; // GPU-side UBO for this material
        uint32_t m_MaterialUBOBinding = 0;

        Ref<ShaderResourceSetLayout> m_ResourceSetLayout;
        Ref<ShaderResourceSet> m_ResourceSet;

        // Binding Slot -> Texture2D
        std::unordered_map<uint32_t, Ref<Texture2D>> m_Textures;
        bool m_Dirty = true;
        bool m_ResourceSetDirty = true;
    };
}