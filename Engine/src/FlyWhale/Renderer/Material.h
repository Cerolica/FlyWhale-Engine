#pragma once

#include "FlyWhale/Core/Core.h"
#include "FlyWhale/Math/Math.h"
#include "FlyWhale/Renderer/Texture.h"
#include "FlyWhale/Renderer/Shader.h"
#include <string>

namespace FlyWhale
{

    class Material
    {
    public:
        virtual ~Material() = default;

        virtual void Invalidate() = 0;
        virtual void Bind() = 0;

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

        // Getters (essential for ImGui Inspector panels)
        virtual float& GetFloat(const std::string& name) = 0;
        virtual Vector4& GetVector4(const std::string& name) = 0;
        virtual Ref<Texture2D> GetTexture2D(const std::string& name) = 0;

        virtual Ref<Shader> GetShader() const = 0;
        virtual const std::string& GetName() const = 0;

        static Ref<Material> Create(const Ref<Shader>& shader, const std::string& name = "");
    
    };
}