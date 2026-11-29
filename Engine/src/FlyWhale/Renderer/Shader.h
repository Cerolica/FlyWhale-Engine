#pragma once

#include <string>
#include <unordered_map>

#include "FlyWhale/Math/Math.h"
#include "ShaderUniform.h"

namespace FlyWhale
{
    class Shader
    {
    public:
        virtual ~Shader() = default;

        virtual void Bind() const = 0;
        virtual void Unbind() const = 0;

        virtual void SetInt(const std::string& name, int value) = 0;
        virtual void SetIntArray(const std::string& name, int* values, uint32_t count) = 0;
        virtual void SetFloat(const std::string& name, float value) = 0;
        virtual void SetFloat2(const std::string& name, const Vector2& values) = 0;
        virtual void SetFloat3(const std::string& name, const Vector3& values) = 0;
        virtual void SetFloat4(const std::string& name, const Vector4& values) = 0;
        virtual void SetMat3(const std::string& name, const Matrix3& values) = 0;
        virtual void SetMat4(const std::string& name, const Matrix4& values) = 0;

        virtual const std::string& GetName() const = 0;

        virtual const std::unordered_map<std::string, ShaderBuffer>& GetShaderBuffers() const = 0;
        virtual const std::unordered_map<std::string, ShaderResourceDeclaration>& GetResources() const = 0;

        static Ref<Shader> Create(const std::string& virutalPath);
        static Ref<Shader> Create(const std::string& name, const std::string& vertexSrc, const std::string& fragmentSrc);
    };

    class ShaderLibrary
    {
    public:
        void Add(const Ref<Shader>& shader);
        void Add(const std::string& name, const Ref<Shader>& shader);
        Ref<Shader> Load(const std::string& filepath);
        Ref<Shader> Load(const std::string& name, const std::string& filepath);

        Ref<Shader> Get(const std::string& name);

        bool Exists(const std::string& name) const;
    private:
        std::unordered_map<std::string, Ref<Shader>> m_Shaders;
    };
}