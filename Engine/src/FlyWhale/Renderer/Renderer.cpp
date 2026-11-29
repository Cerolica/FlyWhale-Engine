#include "fwpch.h"
#include "Renderer.h"

#include "Platform/OpenGL/OpenGLShader.h"
#include "Renderer2D.h"
#include "RendererUI.h"
#include "ShaderCompiler.h"

namespace FlyWhale
{

    Scope<RendererAPI> Renderer::s_RendererAPI = nullptr;
    Scope<Renderer::RendererData> Renderer::s_Data = nullptr;

    void Renderer::Init(const RendererConfig& config)
    {
        FW_PROFILE_FUNCTION();

        s_Data = CreateScope<RendererData>();
        s_Data->Config = config;

        s_RendererAPI = RendererAPI::Create();
        s_RendererAPI->Init();

        // Initialize Slang ShaderCompiler before any shaders are loaded
        ShaderCompiler::Init();

        // Create SwapChain
        SwapChainSpecification swapChainSpec;
        swapChainSpec.NativeWindowHandle = config.NativeWindowHandle;
        swapChainSpec.Width = config.WindowWidth;
        swapChainSpec.Height = config.WindowHeight;
        swapChainSpec.VSync = config.VSync;
        swapChainSpec.FramesInFlight = config.FramesInFlight;
        s_Data->SwapChain = SwapChain::Create(swapChainSpec);

        s_Data->CommandBuffers.resize(config.FramesInFlight);
        for (uint32_t i = 0; i < config.FramesInFlight; i++)
            s_Data->CommandBuffers[i] = RenderCommandBuffer::Create();

        Renderer2D::Init();
        RendererUI::Init();
    }

    void Renderer::Shutdown()
    {
        FW_PROFILE_FUNCTION();

        Renderer2D::Shutdown();
        RendererUI::Shutdown();

        s_Data->CommandBuffers.clear();
        s_Data->SwapChain.reset();
        s_Data.reset();

        ShaderCompiler::Shutdown();

        s_RendererAPI->Shutdown();
        s_RendererAPI.reset();
    }

    void Renderer::OnWindowResize(uint32_t width, uint32_t height)
    {
        // Viewport is now set per-command-buffer / per-render-pass,
        // so OnWindowResize only needs to handle swapchain recreation in Vulkan.
        //RenderCommand::SetViewport(0, 0, width, height);
        if (s_Data && s_Data->SwapChain)
            s_Data->SwapChain->OnResize(width, height);
    }

    void Renderer::BeginFrame()
    {
        FW_PROFILE_FUNCTION();

        // Wait for frame fence & acquire backbuffer image
        s_Data->SwapChain->BeginFrame();

        // Begin recording the command buffer for the current frame-in-flight
        uint32_t frameIndex = s_Data->SwapChain->GetCurrentFrameIndex();
        s_Data->CommandBuffers[frameIndex]->Begin();

        Renderer2D::BeginFrame(frameIndex);
        RendererUI::BeginFrame(frameIndex);
    }

    void Renderer::EndFrame()
    {
        auto& cmd = s_Data->CommandBuffers[GetCurrentFrameIndex()];
        cmd->End();
        cmd->Submit();
    }

    void Renderer::Present()
    {
        // Present backbuffer and advance CurrentFrameIndex inside SwapChain
        s_Data->SwapChain->Present();
    }

    SwapChain& Renderer::GetSwapChain()
    {
        FW_CORE_ASSERT(s_Data && s_Data->SwapChain, "SwapChain is not initialized!");
        return *s_Data->SwapChain;
    }

    Ref<RenderPass> Renderer::GetSwapChainRenderPass()
    {
        FW_CORE_ASSERT(s_Data && s_Data->SwapChain, "SwapChain is not initialized!");
        return s_Data->SwapChain->GetRenderPass();
    }

    const Ref<RenderCommandBuffer>& Renderer::GetActiveCommandBuffer()
    {
        return s_Data->CommandBuffers[GetCurrentFrameIndex()];
    }

    uint32_t Renderer::GetCurrentFrameIndex()
    {
        return s_Data->SwapChain->GetCurrentFrameIndex();
    }

    uint32_t Renderer::GetFramesInFlight()
    {
        return s_Data->SwapChain->GetFramesInFlight();
    }

    void Renderer::BeginRenderPass(const Ref<RenderCommandBuffer>& commandBuffer, const Ref<RenderPass>& renderPass)
    {
        commandBuffer->BeginRenderPass(renderPass);
    }

    void Renderer::EndRenderPass(const Ref<RenderCommandBuffer>& commandBuffer)
    {
        commandBuffer->EndRenderPass();
    }
}