#include "fwpch.h"
#include "OpenGLSwapChain.h"

#include <GLFW/glfw3.h>
#include <glad/glad.h>

namespace FlyWhale
{

    OpenGLSwapChain::OpenGLSwapChain(const SwapChainSpecification& spec)
        : m_Spec(spec), m_WindowHandle(static_cast<GLFWwindow*>(spec.NativeWindowHandle))
    {
        FW_CORE_ASSERT(m_WindowHandle, "OpenGLSwapChain requires a valid GLFWwindow handle!");

        SetVSync(m_Spec.VSync);

        // TargetFramebuffer = nullptr means "default backbuffer (FBO 0)"
        RenderPassSpecification passSpec;
        passSpec.TargetFramebuffer = nullptr;
        passSpec.ColorLoadOp = AttachmentLoadOp::Clear;
        passSpec.ColorStoreOp = AttachmentStoreOp::Store;
        passSpec.DepthLoadOp = AttachmentLoadOp::Clear;
        passSpec.DepthStoreOp = AttachmentStoreOp::DontCare;
        passSpec.DebugName = "SwapChainRenderPass";
        m_SwapChainRenderPass = RenderPass::Create(passSpec);
    }

    void OpenGLSwapChain::BeginFrame()
    {
        // OpenGL manages frame synchronization implicitly in the driver.
        // In Vulkan/D3D12, this waits on the frame fence and calls vkAcquireNextImageKHR.
    }

    void OpenGLSwapChain::Present()
    {
        glfwSwapBuffers(m_WindowHandle);
        m_CurrentFrameIndex = (m_CurrentFrameIndex + 1) % m_Spec.FramesInFlight;
    }

    void OpenGLSwapChain::OnResize(uint32_t width, uint32_t height)
    {
        if (width == 0 || height == 0)
            return;

        m_Spec.Width = width;
        m_Spec.Height = height;
        glViewport(0, 0, width, height);
    }

    void OpenGLSwapChain::SetVSync(bool enabled)
    {
        m_Spec.VSync = enabled;
        glfwSwapInterval(enabled ? 1 : 0);
    }
} 