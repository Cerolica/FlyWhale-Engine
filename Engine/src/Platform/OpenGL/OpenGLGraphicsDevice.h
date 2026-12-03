#pragma once

#include <vector>
#include <glad/glad.h>

#include "FlyWhale/Renderer/GraphicsDevice.h"
#include "FlyWhale/Renderer/DynamicBufferAllocator.h"

namespace FlyWhale
{
    class OpenGLGraphicsDevice : public GraphicsDevice
    {
    public:
        explicit OpenGLGraphicsDevice(const GraphicsDeviceSpecification& spec);
        virtual ~OpenGLGraphicsDevice() override;

        // 1. Frame Lifecycle & Synchronization
        virtual void BeginFrame() override;
        virtual void EndFrame()   override;
        virtual void WaitIdle()   override;

        virtual uint32_t GetCurrentFrameIndex() const override 
            { return m_CurrentFrameIndex; }
        virtual uint32_t GetFramesInFlight()    const override 
            { return m_Spec.FramesInFlight; }

        // 2. Centralized RHI Resource Factories
        virtual Ref<GPUBuffer> CreateBuffer(
            const GPUBufferSpecification& spec
        ) override;

        virtual Ref<Texture2D> CreateTexture2D(
            const TextureSpecification& spec
        ) override;

        virtual Ref<Shader> CreateShader(
            const std::string& virtualPath
        ) override;

        virtual Ref<ShaderResourceSetLayout> CreateShaderResourceSetLayout(
            const ShaderResourceSetLayoutSpecification& spec
        ) override;

        virtual Ref<ShaderResourceSet> CreateShaderResourceSet(
            const Ref<ShaderResourceSetLayout>& layout
        ) override;

        virtual Ref<RenderPipeline> CreateRenderPipeline(
            const RenderPipelineSpecification& spec
        ) override;

        virtual Ref<RenderCommandBuffer> CreateCommandBuffer(
            const std::string& debugName = ""
        ) override;

        virtual Ref<SwapChain> CreateSwapChain(
            const SwapChainSpecification& spec
        ) override;

        // 3. Per-Frame Transient Ring Allocators
        virtual BufferAllocation AllocateDynamicUniform(uint64_t size) override;
        virtual BufferAllocation AllocateDynamicVertex(
            uint64_t size, 
            uint64_t alignment = 16
        ) override;

        // 4. Buffer Transfers, Command Submission & Hardware Introspection
        virtual void CopyBuffer(
            const Ref<GPUBuffer>& src,
            const Ref<GPUBuffer>& dst,
            uint64_t size,
            uint64_t srcOffset = 0,
            uint64_t dstOffset = 0
        ) override;

        virtual void Submit(
            const Ref<RenderCommandBuffer>& commandBuffer,
            QueueType queue = QueueType::Graphics
        ) override;

        virtual const GDeviceCapabilities& GetCapabilities() const override 
            { return m_Capabilities; }
        virtual RendererAPI::API GetAPI() const override 
            { return RendererAPI::API::OpenGL; }
        virtual const std::string& GetDeviceName() const override 
            { return m_Capabilities.DeviceName; }

    private:
        void QueryCapabilities();
        void InitDebugMessenger();
        void WaitForFrameFence(uint32_t frameIndex);

    private:
        GraphicsDeviceSpecification m_Spec;
        GDeviceCapabilities          m_Capabilities;

        uint32_t m_CurrentFrameIndex = 0;

        // Per-frame-in-flight GPU sync objects preventing CPU ring-buffer 
        // overwrites while GPU is reading
        std::vector<GLsync> m_FrameFences;

        // Built-in transient ring allocators powered by DynamicBufferAllocator
        DynamicBufferAllocator m_DynamicUniformAllocator;
        DynamicBufferAllocator m_DynamicVertexAllocator;
    };
}