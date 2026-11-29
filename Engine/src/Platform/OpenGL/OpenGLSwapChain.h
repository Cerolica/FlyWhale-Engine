#pragma once
#include "FlyWhale/Renderer/SwapChain.h"

struct GLFWwindow;

namespace FlyWhale
{

    class OpenGLSwapChain : public SwapChain
    {
    public:
        OpenGLSwapChain(const SwapChainSpecification& spec);
        virtual ~OpenGLSwapChain() override = default;

        virtual void BeginFrame() override;
        virtual void Present() override;
        virtual void OnResize(uint32_t width, uint32_t height) override;

        virtual void SetVSync(bool enabled) override;
        virtual bool IsVSync() const override { return m_Spec.VSync; }

        virtual uint32_t GetWidth() const override { return m_Spec.Width; }
        virtual uint32_t GetHeight() const override { return m_Spec.Height; }

        virtual uint32_t GetCurrentFrameIndex() const override { return m_CurrentFrameIndex; }
        virtual uint32_t GetFramesInFlight() const override { return m_Spec.FramesInFlight; }

        virtual Ref<RenderPass> GetRenderPass() const override { return m_SwapChainRenderPass; }

    private:
        SwapChainSpecification m_Spec;
        GLFWwindow* m_WindowHandle = nullptr;
        uint32_t m_CurrentFrameIndex = 0;
        Ref<RenderPass> m_SwapChainRenderPass;
    };
}