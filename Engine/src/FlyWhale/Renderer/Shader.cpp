#include "fwpch.h"
#include "Shader.h"

#include "Renderer.h"
#include "Platform/OpenGL/OpenGLShader.h"

namespace FlyWhale
{

    Ref<Shader> Shader::Create(const std::string& virtualPath)
    {
        switch (Renderer::GetAPI())
        {
            case RendererAPI::API::None:     FW_CORE_ASSERT(false, "RendererAPI::None is currently not supported!"); return nullptr;
            case RendererAPI::API::OpenGL:   return CreateRef<OpenGLShader>(virtualPath);  
        }

        FW_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }

    Ref<Shader> Shader::Create(const std::string& name, const std::string& vertexSrc, const std::string& fragmentSrc)
    {
        switch (Renderer::GetAPI())
        {
            case RendererAPI::API::None:     FW_CORE_ASSERT(false, "RendererAPI::None is currently not supported!"); return nullptr;
            case RendererAPI::API::OpenGL:   return CreateRef<OpenGLShader>(name, vertexSrc, fragmentSrc);  
        }

        FW_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }

    void ShaderLibrary::Add(const std::string& name, const Ref<Shader>& shader)
    {
        FW_CORE_ASSERT(shader != nullptr, "Cannot add null shader to ShaderLibrary!");
        FW_CORE_ASSERT(!Exists(name), "Shader '{0}' already exists in ShaderLibrary!", name);
        if (!shader)
            return;

        m_Shaders[name] = shader;
    }

    void ShaderLibrary::Add(const Ref<Shader>& shader)
    {
        FW_CORE_ASSERT(shader != nullptr, "Cannot add null shader to ShaderLibrary!");
        if (!shader)
            return;

        Add(shader->GetName(), shader);
    }

    Ref<Shader> ShaderLibrary::Load(const std::string& virtualPath)
    {
        auto shader = Shader::Create(virtualPath);
        Add(shader);
        return shader;
    }

    Ref<Shader> ShaderLibrary::Load(const std::string& name, const std::string& virtualPath)
    {
        auto shader = Shader::Create(virtualPath);
        Add(name, shader);
        return shader;
    }

    Ref<Shader> ShaderLibrary::GetOrLoad(const std::string& name, const std::string& virtualPath)
    {
        if (auto existing = Get(name))
            return existing;

        return Load(name, virtualPath);
    }

    Ref<Shader> ShaderLibrary::Get(const std::string& name)
    {
        auto it = m_Shaders.find(name);
        if (it == m_Shaders.end())
        {
            FW_CORE_WARN("ShaderLibrary: Shader '{0}' not found!", name);
            return nullptr;
        }
        return it->second;
    }

    bool ShaderLibrary::Exists(const std::string& name) const
    {
        return m_Shaders.find(name) != m_Shaders.end();
    }

    void ShaderLibrary::Remove(const std::string& name)
    {
        m_Shaders.erase(name);
    }

    void ShaderLibrary::Clear()
    {
        m_Shaders.clear();
    }

}