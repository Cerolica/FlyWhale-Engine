#include "fwpch.h"
#include"UniformBuffer.h"

#include "Renderer.h"

#include "Platform/OpenGL/OpenGLUniformBuffer.h"

namespace FlyWhale
{

    Ref<UniformBuffer> UniformBuffer::Create(uint32_t size)
    {
        switch (Renderer::GetAPI())
        {
            case RendererAPI::API::None:     FW_CORE_ASSERT(false, "RendererAPI::None is currently not supported!"); return nullptr;
            case RendererAPI::API::OpenGL:   return CreateRef<OpenGLUniformBuffer>(size);  
        }

        FW_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }
}