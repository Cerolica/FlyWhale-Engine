#pragma once

#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

#include "FlyWhale/Core/Core.h"
#include "FlyWhale/Renderer/RendererAPI.h"
#include "FlyWhale/Renderer/GPUBuffer.h"
#include "FlyWhale/Renderer/Texture.h"
#include "FlyWhale/Renderer/Shader.h"
#include "FlyWhale/Renderer/ShaderResourceSet.h"
#include "FlyWhale/Renderer/RenderPipeline.h"
#include "FlyWhale/Renderer/RenderCommandBuffer.h"
#include "FlyWhale/Renderer/SwapChain.h"

namespace FlyWhale
{

    // Forward declarations for RHI specifications
    struct TextureSpecification;
    struct SamplerSpecification;
    struct RenderPipelineSpecification;
    struct SwapChainSpecification;
    class Sampler;

    enum class QueueType : uint8_t
    {
        Graphics = 0, // Main rendering + compute + transfer
        Compute,      // Async compute queue (falls back to Graphics if hardware lacks dedicated queue)
        Transfer      // Dedicated DMA copy queue for async asset streaming
    };

    // Hardware limits and alignment requirements queried once at device creation.
    struct GDeviceCapabilities
    {
        std::string DeviceName;
        std::string VendorName;
        std::string APIVersion;

        uint32_t MaxTexture2DSize              = 4096;
        uint32_t MaxTextureCubeSize            = 4096;
        uint32_t MaxTextureArrayLayers         = 256;
        uint32_t MaxColorAttachments           = 8;
        uint32_t MaxBoundDescriptorSets        = 4;

        uint32_t MaxComputeWorkGroupCount[3]    = { 65535, 65535, 65535 };
        uint32_t MaxComputeWorkGroupSize[3]     = { 1024, 1024, 64 };
        uint32_t MaxComputeWorkGroupInvocations = 1024;

        // Mandatory alignment for SetUniformBufferRange offsets (often 256B on NVIDIA/DX12)
        uint64_t MinUniformBufferOffsetAlignment = 256; 
        // Mandatory alignment for SSBO slice offsets
        uint64_t MinStorageBufferOffsetAlignment  = 64;
        uint64_t MaxUniformBufferRange           = 65536;

        float    MaxSamplerAnisotropy          = 16.0f;
        float    TimestampPeriodNanoseconds    = 1.0f;

        bool SupportsCompute           = true;
        bool SupportsPersistentMapping = true;
        bool SupportsIndirectDraw      = true;
        bool SupportsBindlessTextures  = false;
        bool SupportsTimestampQueries  = true;
    };

    struct GraphicsDeviceSpecification
    {
        RendererAPI::API API     = RendererAPI::API::OpenGL;
        // 2 (double-buffered) or 3 (triple-buffered)
        uint32_t FramesInFlight  = 3;    
        // 4 MB per frame-in-flight for transient UBO/vertex data  
        uint64_t DynamicRingSize = 4 * 1024 * 1024;
        // Enables OpenGL KHR_debug / Vulkan Validation Layers / DX12 Debug Layer
        bool EnableValidation    = true;    
        bool PreferDiscreteGPU   = true;
        // Needed on OpenGL/WGL/GLX before context creation
        void* NativeWindowHandle = nullptr; 
        void* NativeDisplayHandle = nullptr; // HDC / Display* / wl_display*
        std::string ApplicationName = "FlyWhale Application";
    };

    // Defers destruction of raw GPU handles until all in-flight frames 
    // referencing them have completed
    class DeferredDeletionQueue
    {
    public:
        void Init(uint32_t framesInFlight);
        void Shutdown();

        // Thread-safe: any worker thread dropping a Ref<GPUBuffer> or 
        // Ref<Texture> can enqueue safely
        void Enqueue(
            uint32_t currentFrameIndex, 
            std::function<void()>&& deleteFunc
        );

        // Executes all deletions queued for `frameIndex` once that frame slot 
        // is re-acquired
        void FlushFrame(uint32_t frameIndex);

        // Immediately executes all queued deletions across all frame slots 
        // (call only after WaitIdle())
        void FlushAll();
    private:
        std::mutex m_Mutex;
        std::vector<std::vector<std::function<void()>>> m_DeletionQueues;
    };

    class GraphicsDevice
    {
    public:
        virtual ~GraphicsDevice();

        // --------------------------------------------------------------------
        // 1. Frame Lifecycle & Synchronization
        // --------------------------------------------------------------------
        // Advances m_CurrentFrameIndex, waits for that frame slot's GPU fence 
        // (Vulkan/DX12),
        // flushes the deferred deletion queue for that slot, and resets its 
        // dynamic ring allocator.
        virtual void BeginFrame() = 0;
        virtual void EndFrame()   = 0;

        // Blocks CPU until all submitted GPU work finishes (used on resize and 
        // shutdown).
        virtual void WaitIdle() = 0;

        virtual uint32_t GetCurrentFrameIndex() const = 0;
        virtual uint32_t GetFramesInFlight()    const = 0;
        
        // Schedules a native GPU resource cleanup lambda to execute safely 
        // after FramesInFlight frames.
        virtual void SubmitResourceFree(std::function<void()>&& freeFn) = 0;

        // --------------------------------------------------------------------
        // 2. Centralized RHI Resource Factories
        // --------------------------------------------------------------------
        virtual Ref<GPUBuffer> CreateBuffer(
            const GPUBufferSpecification& spec
        ) = 0;
        virtual Ref<Texture2D> CreateTexture2D(
            const TextureSpecification& spec
        ) = 0;
        virtual Ref<Shader> CreateShader(const std::string& virtualPath) = 0;
        virtual Ref<ShaderResourceSetLayout> CreateShaderResourceSetLayout(
            const ShaderResourceSetLayoutSpecification& spec
        ) = 0;
        virtual Ref<ShaderResourceSet> CreateShaderResourceSet(
            const Ref<ShaderResourceSetLayout>& layout
        ) = 0;
        virtual Ref<RenderPipeline> CreateRenderPipeline(
            const RenderPipelineSpecification& spec
        ) = 0;
        virtual Ref<RenderCommandBuffer> CreateCommandBuffer(
            const std::string& debugName = ""
        ) = 0;
        virtual Ref<SwapChain> CreateSwapChain(
            const SwapChainSpecification& spec
        ) = 0;
        
        // ------------------------------------------------------------------
        // 3. Per-Frame Transient Ring Allocators (Zero-Stall Dynamic Data)
        // ------------------------------------------------------------------
        
        // Automatically aligns allocation size to 
        // DeviceCapabilities::MinUniformBufferOffsetAlignment.
        virtual BufferAllocation AllocateDynamicUniform(uint64_t size) = 0;
        virtual BufferAllocation AllocateDynamicVertex(
            uint64_t size, 
            uint64_t alignment = 16
        ) = 0;
        
        // --------------------------------------------------------------------
        // 4. Buffer Transfers, Command Submission & Hardware Introspection
        // --------------------------------------------------------------------
        virtual void CopyBuffer(
            const Ref<GPUBuffer>& src,
            const Ref<GPUBuffer>& dst,
            uint64_t size,
            uint64_t srcOffset = 0,
            uint64_t dstOffset = 0
        ) = 0;

        virtual void Submit(
            const Ref<RenderCommandBuffer>& commandBuffer, 
            QueueType queue = QueueType::Graphics
        ) = 0;

        virtual const GDeviceCapabilities& GetCapabilities() const = 0;
        virtual RendererAPI::API          GetAPI()          const = 0;
        virtual const std::string&        GetDeviceName()   const = 0;

        // --------------------------------------------------------------------
        // 5. Singleton Lifecycle (Owned by Application)
        // --------------------------------------------------------------------
        static Scope<GraphicsDevice> Create(
            const GraphicsDeviceSpecification& spec
        );
        static void SetActive(GraphicsDevice* device);
        static GraphicsDevice& Get();
        static bool IsInitialized();

    protected:
        GraphicsDevice() = default;
        DeferredDeletionQueue m_DeletionQueue;

    private:
        static GraphicsDevice* s_Instance;
    };
}