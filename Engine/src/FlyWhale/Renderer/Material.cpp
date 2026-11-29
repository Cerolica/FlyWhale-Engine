#include "fwpch.h"
#include "Material.h"

#include "FlyWhale/Renderer/Renderer.h"
#include "Platform/OpenGL/OpenGLMaterial.h"

namespace FlyWhale
{
    Ref<Material> Material::Create(const Ref<Shader>& shader, const std::string& name)
    {
        switch (Renderer::GetAPI())
        {
            case RendererAPI::API::None:     FW_CORE_ASSERT(false, "RendererAPI::None is currently not supported!"); return nullptr;
            case RendererAPI::API::OpenGL:   return CreateRef<OpenGLMaterial>(shader, name);
            
        }

        FW_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }

}