#pragma once

#include "FlyWhale/Renderer/Shader.h"

// TODO: REMOVE!
typedef unsigned int GLenum;

namespace FlyWhale
{
    class OpenGLShader : public Shader
    {
    public:
        OpenGLShader(const std::string& virutalPath);
        OpenGLShader(const std::string& name, const std::string& vertexSrc, const std::string& fragmentSrc);
        virtual ~OpenGLShader();

        virtual void Bind() const override;
        virtual void Unbind() const override;

        virtual void SetInt(const std::string& name, int value) override;
        virtual void SetIntArray(const std::string& name, int* values, uint32_t count) override;
        
        virtual void SetFloat(const std::string& name, float value) override;
        virtual void SetFloat2(const std::string& name, const Vector2& values) override;
        virtual void SetFloat3(const std::string& name, const Vector3& values) override;
        virtual void SetFloat4(const std::string& name, const Vector4& values) override;
        virtual void SetMat3(const std::string& name, const Matrix3& values) override;
        virtual void SetMat4(const std::string& name, const Matrix4& values) override;

        virtual const std::string& GetName() const override { return m_Name; }

        virtual const std::unordered_map<std::string, ShaderBuffer>& GetShaderBuffers() const override { return m_Buffers; }
        virtual const std::unordered_map<std::string, ShaderResourceDeclaration>& GetResources() const override { return m_Resources; }

        void UploadUniformInt(const std::string& name, int value);
        void UploadUniformIntArray(const std::string& name, int* values, uint32_t count);

        void UploadUniformFloat(const std::string& name, float value);
        void UploadUniformFloat2(const std::string& name, const Vector2& values);
        void UploadUniformFloat3(const std::string& name, const Vector3& values);
        void UploadUniformFloat4(const std::string& name, const Vector4& values);

        void UploadUniformMat3(const std::string& name, const Matrix3& matrix);
        void UploadUniformMat4(const std::string& name, const Matrix4& matrix);
    private:
        std::string ReadFile(const std::string& virtualPath);
        std::unordered_map<GLenum, std::string> PreProcess(std::string& source);
        void Compile(std::unordered_map<GLenum, std::string>& shaderSources);
        void Reflect();
    private:
        uint32_t m_RendererID;
        std::string m_Name;

        std::string m_VirutalFilePath;

        std::unordered_map<std::string, ShaderBuffer> m_Buffers;
        std::unordered_map<std::string, ShaderResourceDeclaration> m_Resources;
    };
}