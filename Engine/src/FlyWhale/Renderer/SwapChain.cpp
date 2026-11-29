#include "fwpch.h"
#include "SwapChain.h"
#include "Renderer.h"
#include "Platform/OpenGL/OpenGLSwapChain.h"

namespace FlyWhale
{

    Scope<SwapChain> SwapChain::Create(const SwapChainSpecification& spec)
    {
        switch (Renderer::GetAPI())
        {
            case RendererAPI::API::None:   FW_CORE_ASSERT(false, "RendererAPI::None is not supported!"); return nullptr;
            case RendererAPI::API::OpenGL: return CreateScope<OpenGLSwapChain>(spec);
        }

        FW_CORE_ASSERT(false, "Unknown RendererAPI!");
        return nullptr;
    }
}