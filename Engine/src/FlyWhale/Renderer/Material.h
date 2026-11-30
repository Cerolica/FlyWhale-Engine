#pragma once

#include <cstdint>
#include <string>

#include "FlyWhale/Core/Core.h"
#include "FlyWhale/Math/Math.h"
#include "FlyWhale/Renderer/Texture.h"
#include "FlyWhale/Renderer/Shader.h"

namespace FlyWhale
{

    class Material
    {
    public:
        virtual ~Material() = default;

        virtual void Invalidate() = 0;
        virtual void Bind() = 0;
        virtual void MarkDirty() = 0;

        // Introspection
        virtual bool HasUniform(const std::string& name) const = 0;
        virtual bool HasResource(const std::string& name) const = 0;

        // Scalar & Vector Setters
        virtual void Set(const std::string& name, float value) = 0;
        virtual void Set(const std::string& name, int value) = 0;
        virtual void Set(const std::string& name, uint32_t value) = 0;
        virtual void Set(const std::string& name, bool value) = 0;
        virtual void Set(const std::string& name, const Vector2& value) = 0;
        virtual void Set(const std::string& name, const Vector3& value) = 0;
        virtual void Set(const std::string& name, const Vector4& value) = 0;
        virtual void Set(const std::string& name, const Matrix3& value) = 0;
        virtual void Set(const std::string& name, const Matrix4& value) = 0;

        // Texture Setters
        virtual void Set(const std::string& name, const Ref<Texture2D>& texture) = 0;
        virtual void Set(const std::string& name, const Ref<Texture2D>& texture, uint32_t arrayIndex) = 0;

        // Safe non-mutating Getters (prefer these for serialization & ImGui: read -> edit copy -> Set if changed)
        virtual bool TryGetFloat(const std::string& name, float& outValue) const = 0;
        virtual bool TryGetInt(const std::string& name, int& outValue) const = 0;
        virtual bool TryGetUInt(const std::string& name, uint32_t& outValue) const = 0;
        virtual bool TryGetBool(const std::string& name, bool& outValue) const = 0;
        virtual bool TryGetVector2(const std::string& name, Vector2& outValue) const = 0;
        virtual bool TryGetVector3(const std::string& name, Vector3& outValue) const = 0;
        virtual bool TryGetVector4(const std::string& name, Vector4& outValue) const = 0;

        // Mutable reference Getters (legacy ImGui convenience — marks material dirty)
        virtual float& GetFloat(const std::string& name) = 0;
        virtual Vector4& GetVector4(const std::string& name) = 0;

        // Texture Getters
        virtual Ref<Texture2D> GetTexture2D(const std::string& name) const = 0;
        virtual Ref<Texture2D> GetTexture2D(const std::string& name, uint32_t arrayIndex) const = 0;

        virtual Ref<Shader> GetShader() const = 0;
        virtual const std::string& GetName() const = 0;

        static Ref<Material> Create(const Ref<Shader>& shader, const std::string& name = "");
    
    };
}