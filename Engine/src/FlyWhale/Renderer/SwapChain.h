#pragma once

#include "FlyWhale/Core/Core.h"
#include "FlyWhale/Renderer/RenderPass.h"
#include <cstdint>

namespace FlyWhale
{

    struct SwapChainSpecification
    {
        void* NativeWindowHandle = nullptr; // GLFWwindow*
        uint32_t Width = 1280;
        uint32_t Height = 720;
        bool VSync = true;
        uint32_t FramesInFlight = 3;
    };

    class SwapChain
    {
    public:
        virtual ~SwapChain() = default;

        // Acquires the next backbuffer image and waits for the frame fence (Vulkan/D3D12)
        virtual void BeginFrame() = 0;

        // Presents the rendered image to the screen and advances the frame index
        virtual void Present() = 0;

        // Recreates swapchain images / updates viewport on window resize
        virtual void OnResize(uint32_t width, uint32_t height) = 0;

        virtual void SetVSync(bool enabled) = 0;
        virtual bool IsVSync() const = 0;

        virtual uint32_t GetWidth() const = 0;
        virtual uint32_t GetHeight() const = 0;

        // Frames-in-Flight tracking (0 .. GetFramesInFlight() - 1)
        virtual uint32_t GetCurrentFrameIndex() const = 0;
        virtual uint32_t GetFramesInFlight() const = 0;

        // Returns a RenderPass configured to draw directly to the swapchain backbuffer
        virtual Ref<RenderPass> GetRenderPass() const = 0;

        static Scope<SwapChain> Create(const SwapChainSpecification& spec);
    };
}