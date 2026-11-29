#include "fwpch.h"
#include "RenderPipeline.h"

#include "Renderer.h"

#include "Platform/OpenGL/OpenGLRenderPipeline.h"

namespace FlyWhale
{

    Ref<RenderPipeline> RenderPipeline::Create(const RenderPipelineSpecification& spec)
    {
        switch (Renderer::GetAPI())
        {
            case RendererAPI::API::None:     FW_CORE_ASSERT(false, "RendererAPI::None is currently not supported!"); return nullptr;
            case RendererAPI::API::OpenGL:   return CreateRef<OpenGLRenderPipeline>(spec);  
        }

        FW_CORE_ASSERT(false, "Unknown RendererAPI");
        return nullptr;
    }

}