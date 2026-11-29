#include "fwpch.h"
#include "ShaderResourceSet.h"

#include "Renderer.h"

#include "Platform/OpenGL/OpenGLShaderResourceSet.h"

namespace FlyWhale
{

    Ref<ShaderResourceSetLayout> ShaderResourceSetLayout::Create(const ShaderResourceSetLayoutSpecification& spec)
    {
        switch (Renderer::GetAPI())
        {
            case RendererAPI::API::None:     FW_CORE_ASSERT(false, "RendererAPI::None is currently not supported!"); return nullptr;
            case RendererAPI::API::OpenGL:   return CreateRef<OpenGLShaderResourceSetLayout>(spec);  
        }

        FW_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }

    Ref<ShaderResourceSet> ShaderResourceSet::Create(const Ref<ShaderResourceSetLayout>& layout)
    {
        switch (Renderer::GetAPI())
        {
            case RendererAPI::API::None:     FW_CORE_ASSERT(false, "RendererAPI::None is currently not supported!"); return nullptr;
            case RendererAPI::API::OpenGL:   return CreateRef<OpenGLShaderResourceSet>(layout);  
        }

        FW_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }
}