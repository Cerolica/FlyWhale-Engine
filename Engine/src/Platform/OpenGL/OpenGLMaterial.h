#pragma once

#include <type_traits>
#include <unordered_map>
#include <vector>

#include "FlyWhale/Renderer/Material.h"
#include "FlyWhale/Core/Buffer.h"
#include "FlyWhale/Renderer/UniformBuffer.h"
#include "FlyWhale/Renderer/ShaderResourceSet.h"
#include "FlyWhale/Renderer/ShaderBindingRules.h"

namespace FlyWhale
{

    template<typename T> struct ShaderUniformTypeTraits { static constexpr ShaderUniformType Type = ShaderUniformType::None; };
    template<> struct ShaderUniformTypeTraits<bool>     { static constexpr ShaderUniformType Type = ShaderUniformType::Bool; };
    template<> struct ShaderUniformTypeTraits<int32_t>  { static constexpr ShaderUniformType Type = ShaderUniformType::Int; };
    template<> struct ShaderUniformTypeTraits<uint32_t> { static constexpr ShaderUniformType Type = ShaderUniformType::UInt; };
    template<> struct ShaderUniformTypeTraits<float>    { static constexpr ShaderUniformType Type = ShaderUniformType::Float; };
    template<> struct ShaderUniformTypeTraits<Vector2>  { static constexpr ShaderUniformType Type = ShaderUniformType::Vec2; };
    template<> struct ShaderUniformTypeTraits<Vector3>  { static constexpr ShaderUniformType Type = ShaderUniformType::Vec3; };
    template<> struct ShaderUniformTypeTraits<Vector4>  { static constexpr ShaderUniformType Type = ShaderUniformType::Vec4; };
    template<> struct ShaderUniformTypeTraits<Matrix3>  { static constexpr ShaderUniformType Type = ShaderUniformType::Mat3; };
    template<> struct ShaderUniformTypeTraits<Matrix4>  { static constexpr ShaderUniformType Type = ShaderUniformType::Mat4; };

    class OpenGLMaterial : public Material
    {
    public:
        explicit OpenGLMaterial(const Ref<Shader>& shader, const std::string& name = "");
        virtual ~OpenGLMaterial();

        // Rule of Five: owns raw Buffer memory
        OpenGLMaterial(const OpenGLMaterial&) = delete;
        OpenGLMaterial& operator=(const OpenGLMaterial&) = delete;

        virtual void Invalidate() override;
        virtual void Bind() override;
        virtual void MarkDirty() override { m_Dirty = true; }

        virtual bool HasUniform(const std::string& name) const override { return FindUniformDeclaration(name) != nullptr; }
        virtual bool HasResource(const std::string& name) const override { return FindResourceDeclaration(name) != nullptr; }

        virtual void Set(const std::string& name, float value) override          { SetInternal(name, value); }
        virtual void Set(const std::string& name, int value) override            { SetInternal(name, value); }
        virtual void Set(const std::string& name, uint32_t value) override       { SetInternal(name, value); }
        virtual void Set(const std::string& name, bool value) override;
        virtual void Set(const std::string& name, const Vector2& value) override { SetInternal(name, value); }
        virtual void Set(const std::string& name, const Vector3& value) override { SetInternal(name, value); }
        virtual void Set(const std::string& name, const Vector4& value) override { SetInternal(name, value); }
        virtual void Set(const std::string& name, const Matrix3& value) override;
        virtual void Set(const std::string& name, const Matrix4& value) override { SetInternal(name, value); }

        virtual void Set(const std::string& name, const Ref<Texture2D>& texture) override;
        virtual void Set(const std::string& name, const Ref<Texture2D>& texture, uint32_t arrayIndex) override;

        virtual bool TryGetFloat(const std::string& name, float& outValue) const override     { return TryGetInternal(name, outValue); }
        virtual bool TryGetInt(const std::string& name, int& outValue) const override         { return TryGetInternal(name, outValue); }
        virtual bool TryGetUInt(const std::string& name, uint32_t& outValue) const override   { return TryGetInternal(name, outValue); }
        virtual bool TryGetBool(const std::string& name, bool& outValue) const override;
        virtual bool TryGetVector2(const std::string& name, Vector2& outValue) const override { return TryGetInternal(name, outValue); }
        virtual bool TryGetVector3(const std::string& name, Vector3& outValue) const override { return TryGetInternal(name, outValue); }
        virtual bool TryGetVector4(const std::string& name, Vector4& outValue) const override { return TryGetInternal(name, outValue); }

        virtual float& GetFloat(const std::string& name) override { return GetRefInternal<float>(name); }
        virtual Vector4& GetVector4(const std::string& name) override { return GetRefInternal<Vector4>(name); }
        
        virtual Ref<Texture2D> GetTexture2D(const std::string& name) const override { return GetTexture2D(name, 0); }
        virtual Ref<Texture2D> GetTexture2D(const std::string& name, uint32_t arrayIndex) const override;

        virtual Ref<Shader> GetShader() const override { return m_Shader; }
        virtual const std::string& GetName() const override { return m_Name; }

    private:
        void AllocateStorage();
        const ShaderUniform* FindUniformDeclaration(const std::string& name) const;
        const ShaderResourceDeclaration* FindResourceDeclaration(const std::string& name) const;

        template<typename T>
        void SetInternal(const std::string& name, const T& value)
        {
            static_assert(!std::is_same_v<T, bool> && !std::is_same_v<T, Matrix3>,
                "bool and Matrix3 require std140 packing — use their dedicated Set() overloads!");

            const auto* decl = FindUniformDeclaration(name);
            FW_CORE_ASSERT(decl, "Could not find uniform in material shader!");
            if (!decl) 
            {
                FW_CORE_WARN("Material '{0}': Uniform '{1}' not found in shader '{2}'",
                    m_Name, name, m_Shader->GetName());
                return;
            }

            constexpr ShaderUniformType expectedType = ShaderUniformTypeTraits<T>::Type;
            FW_CORE_ASSERT(decl->Type == expectedType,
                "Material '{0}': Uniform '{1}' type mismatch!", m_Name, name);
            if (decl->Type != expectedType)
                return;

            FW_CORE_ASSERT(sizeof(T) == decl->Size,
                "Material '{0}': Uniform '{1}' size mismatch! Expected {2}, got {3}.",
                m_Name, name, decl->Size, sizeof(T));
            FW_CORE_ASSERT(decl->Offset + sizeof(T) <= m_UniformStorageBuffer.Size,
                "Material '{0}': Uniform '{1}' write out of bounds!", m_Name, name);

            if (sizeof(T) != decl->Size || decl->Offset + sizeof(T) > m_UniformStorageBuffer.Size)
                return;

            m_UniformStorageBuffer.Write(reinterpret_cast<const uint8_t*>(&value), sizeof(T), decl->Offset);
            m_Dirty = true;
        }

        template<typename T>
        bool TryGetInternal(const std::string& name, T& outValue) const
        {
            const auto* decl = FindUniformDeclaration(name);
            if (!decl)
                return false;

            constexpr ShaderUniformType expectedType = ShaderUniformTypeTraits<T>::Type;
            if (decl->Type != expectedType || sizeof(T) != decl->Size ||
                decl->Offset + sizeof(T) > m_UniformStorageBuffer.Size)
            {
                FW_CORE_WARN("Material '{0}': Uniform '{1}' type/size mismatch in TryGet!", m_Name, name);
                return false;
            }

            outValue = m_UniformStorageBuffer.Read<T>(decl->Offset);
            return true;
        }

        template<typename T>
        T& GetRefInternal(const std::string& name)
        {
            static T s_Fallback{};

            const auto* decl = FindUniformDeclaration(name);
            FW_CORE_ASSERT(decl, "Material '{0}': Uniform '{1}' not found!", m_Name, name);
            if (!decl)
                return s_Fallback;

            constexpr ShaderUniformType expectedType = ShaderUniformTypeTraits<T>::Type;
            FW_CORE_ASSERT(decl->Type == expectedType && sizeof(T) == decl->Size,
                "Material '{0}': Uniform '{1}' type/size mismatch!", m_Name, name);
            if (decl->Type != expectedType || sizeof(T) != decl->Size ||
                decl->Offset + sizeof(T) > m_UniformStorageBuffer.Size)
            {
                return s_Fallback;
            }

            // Caller receives a mutable reference, so assume it may be modified
            m_Dirty = true;
            return m_UniformStorageBuffer.Read<T>(decl->Offset);
        }

    private:
        Ref<Shader> m_Shader;
        std::string m_Name;

        // Snapshot of the Set 2 reflection owned by this material (enables O(1) lookup & safe hot-reload)
        ShaderBuffer m_MaterialUBO;
        std::unordered_map<std::string, ShaderResourceDeclaration> m_MaterialResources;

        Buffer m_UniformStorageBuffer;
        Ref<UniformBuffer> m_UniformBuffer; // GPU-side UBO for this material

        Ref<ShaderResourceSetLayout> m_ResourceSetLayout;
        Ref<ShaderResourceSet> m_ResourceSet;

        // Keyed by resource name (not raw binding slot) so textures survive binding shifts on hot-reload
        std::unordered_map<std::string, std::vector<Ref<Texture2D>>> m_Textures;

        bool m_Dirty = true;
        bool m_ResourceSetDirty = true;
    };
}