#pragma once

#include "Editor2DCamera.h"
#include "Shader.h"
#include "RenderCommandBuffer.h"
#include "RendererAPI.h"
#include "SwapChain.h"
#include "FlyWhale/Math/Math.h"

namespace FlyWhale
{

    struct RendererConfig
    {
        void* NativeWindowHandle = nullptr; // GLFWwindow*
        uint32_t WindowWidth = 1280;
        uint32_t WindowHeight = 720;
        bool VSync = true;
        uint32_t FramesInFlight = 3; // 2 or 3 for Vulkan/DX12; works identically for OpenGL
    };

    class Renderer
    {
    public:
        static void Init(const RendererConfig& config = {});
        static void Shutdown();
        static void OnWindowResize(uint32_t width, uint32_t height);

        // Acquires the next swapchain image and begins the active frame's command buffer
        static void BeginFrame();

        // Ends and submits the active frame's command buffer
        static void EndFrame();

        // Presents the swapchain backbuffer (call after ImGuiLayer::End() if using ImGui)
        static void Present();

        static SwapChain& GetSwapChain();
        static Ref<RenderPass> GetSwapChainRenderPass();

        static uint32_t GetCurrentFrameIndex();
        static uint32_t GetFramesInFlight();
        static const Ref<RenderCommandBuffer>& GetActiveCommandBuffer();

        static void BeginRenderPass(const Ref<RenderCommandBuffer>& commandBuffer, const Ref<RenderPass>& renderPass);
        static void EndRenderPass(const Ref<RenderCommandBuffer>& commandBuffer);

        inline static RendererAPI::API GetAPI() { return RendererAPI::GetAPI(); }
    private:
        struct RendererData
        {
            RendererConfig Config;
            Scope<SwapChain> SwapChain;
            std::vector<Ref<RenderCommandBuffer>> CommandBuffers;
        };

        static Scope<RendererAPI> s_RendererAPI;
        static Scope<RendererData> s_Data;
    };

}