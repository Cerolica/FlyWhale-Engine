#include "fwpch.h"
#include "RenderCommandBuffer.h"

#include "FlyWhale/Renderer/RendererAPI.h"
#include "Platform/OpenGL/OpenGLRenderCommandBuffer.h"

namespace FlyWhale
{
    /*
    Ref<RenderCommandBuffer> RenderCommandBuffer::Create(uint32_t count, const std::string& debugName)
    {
        switch (RendererAPI::GetAPI())
        {
            case RendererAPI::API::None:   FW_CORE_ASSERT(false, "RendererAPI::None is currently not supported!"); return nullptr;
            case RendererAPI::API::OpenGL: return CreateRef<OpenGLRenderCommandBuffer>(debugName);
        }

        FW_CORE_ASSERT(false, "Unknown RendererAPI!");
        return nullptr;
    }
    */

    Ref<RenderCommandBuffer> RenderCommandBuffer::Create(size_t pageSize)
    {
        switch (RendererAPI::GetAPI())
        {
            case RendererAPI::API::None:   FW_CORE_ASSERT(false, "RendererAPI::None is currently not supported!"); return nullptr;
            case RendererAPI::API::OpenGL: return CreateRef<OpenGLRenderCommandBuffer>(pageSize);
        }

        FW_CORE_ASSERT(false, "Unknown RendererAPI!");
        return nullptr;
    }
}