#pragma once

#include <cstdint>
#include <string>
#include <type_traits>

#include "FlyWhale/Core/Core.h"
#include "FlyWhale/Renderer/GPUBuffer.h"
#include "FlyWhale/Renderer/Shader.h"
#include "FlyWhale/Renderer/ShaderResourceSet.h"
#include "FlyWhale/Renderer/RenderPass.h"
#include "FlyWhale/Renderer/RenderPipeline.h"
#include "FlyWhale/Renderer/Material.h"

namespace FlyWhale
{

    enum class MemoryBarrierFlags : uint32_t
    {
        None                 = 0,
        VertexAttributeFetch = 1 << 0, // Compute wrote SSBO -> Vertex stage reads as VBO
        IndexFetch           = 1 << 1, // Compute wrote SSBO -> Input assembler reads as IBO
        UniformFetch         = 1 << 2, // Compute/Transfer wrote -> Shader reads as UBO
        ShaderStorage        = 1 << 3, // Compute/Fragment SSBO read-after-write
        IndirectCommand      = 1 << 4, // Compute wrote Indirect args -> DrawIndirect / DispatchIndirect
        TextureFetch         = 1 << 5, // Image/RenderTarget write -> Shader texture sample
        ImageAccess          = 1 << 6, // Compute imageStore -> subsequent imageLoad/Store
        Framebuffer          = 1 << 7, // RenderTarget write -> subsequent RenderPass read
        BufferUpdate         = 1 << 8, // Transfer/CopyBuffer -> subsequent buffer read
        All                  = 0xFFFFFFFFu
    };

    inline constexpr MemoryBarrierFlags operator|(MemoryBarrierFlags a, MemoryBarrierFlags b)
    {
        return static_cast<MemoryBarrierFlags>(
            static_cast<std::underlying_type_t<MemoryBarrierFlags>>(a) |
            static_cast<std::underlying_type_t<MemoryBarrierFlags>>(b)
        );
    }

    inline constexpr MemoryBarrierFlags operator&(MemoryBarrierFlags a, MemoryBarrierFlags b)
    {
        return static_cast<MemoryBarrierFlags>(
            static_cast<std::underlying_type_t<MemoryBarrierFlags>>(a) &
            static_cast<std::underlying_type_t<MemoryBarrierFlags>>(b)
        );
    }

    inline constexpr bool HasFlag(MemoryBarrierFlags value, MemoryBarrierFlags flag)
    {
        return (value & flag) == flag;
    }

    // Standard GPU indirect argument structs (matches OpenGL, Vulkan, and D3D12 layouts)
    struct DrawIndirectCommand
    {
        uint32_t VertexCount;
        uint32_t InstanceCount;
        uint32_t FirstVertex;
        uint32_t FirstInstance;
    };

    struct DrawIndexedIndirectCommand
    {
        uint32_t IndexCount;
        uint32_t InstanceCount;
        uint32_t FirstIndex;
        int32_t  VertexOffset;
        uint32_t FirstInstance;
    };

    struct DispatchIndirectCommand
    {
        uint32_t GroupCountX;
        uint32_t GroupCountY;
        uint32_t GroupCountZ;
    };

    class RenderCommandBuffer
    {
    public:
        virtual ~RenderCommandBuffer() = default;

        // --------------------------------------------------------------------
        // 1. Recording Lifecycle
        // --------------------------------------------------------------------
        virtual void Begin() = 0;
        virtual void End() = 0;

        // Replays recorded commands onto the GPU (invoked by GraphicsDevice::Submit)
        virtual void Execute() = 0;

        virtual const std::string& GetDebugName() const = 0;

        // --------------------------------------------------------------------
        // 2. Render Pass Scope & Dynamic Viewport / Scissor
        // --------------------------------------------------------------------
        virtual void BeginRenderPass(const Ref<RenderPass>& renderPass) = 0;
        virtual void EndRenderPass() = 0;

        // Dynamic viewport / scissor
        virtual void SetViewport(
            uint32_t x, 
            uint32_t y, 
            uint32_t width, 
            uint32_t height, 
            float minDepth = 0.0f, 
            float maxDepth = 1.0f) = 0;
        virtual void SetScissor(
            uint32_t x, 
            uint32_t y, 
            uint32_t width, 
            uint32_t height) = 0;
        virtual void DisableScissor() = 0;

        // --------------------------------------------------------------------
        // 3. Pipeline, Descriptor Sets, Materials & Push Constants
        // --------------------------------------------------------------------
        virtual void BindPipeline(const Ref<RenderPipeline>& pipeline) = 0;
        virtual void BindMaterial(const Ref<Material>& material) = 0;
        virtual void BindShaderResourceSet(
            uint32_t setIndex, 
            const Ref<ShaderResourceSet>& resourceSet) = 0;

        // Ultra-fast per-draw inline constants (up to 128 bytes; zero heap allocation)
        virtual void PushConstants(
            ShaderStage stage, 
            uint32_t offset, 
            uint32_t size, 
            const void* data) = 0;
        
        template<typename T>
        void PushConstants(ShaderStage stages, const T& value, uint32_t offset = 0)
        {
            static_assert(
                td::is_trivially_copyable_v<T>, 
                "PushConstants payload must be trivially copyable!");
            PushConstants(stages, offset, sizeof(T), &value);
        }

        // --------------------------------------------------------------------
        // 4. Unified Vertex & Index Buffer Bindings
        // --------------------------------------------------------------------
        virtual void BindVertexBuffer(
            const Ref<GPUBuffer>& vertexBuffer,
            uint32_t bindingSlot = 0,
            uint64_t offset = 0) = 0;
        virtual void BindIndexBuffer(
            const Ref<GPUBuffer>& indexBuffer, 
            IndexType indexType = IndexType::UInt32,
            uint64_t offset = 0) = 0;
        
        // --------------------------------------------------------------------
        // 5. Direct, Instanced & GPU-Driven Indirect Draw Commands
        // --------------------------------------------------------------------
        virtual void Draw(uint32_t vertexCount, uint32_t firstVertex = 0) = 0;

        // Low-level draw (assumes pipeline, material, VB, IB are already bound)
        virtual void DrawIndexed(
            uint32_t indexCount, 
            uint32_t firstIndex = 0, 
            int32_t vertexOffset = 0) = 0;
        
        virtual void DrawInstanced(
            uint32_t vertexCount,
            uint32_t instanceCount,
            uint32_t firstVertex = 0,
            uint32_t firstInstance = 0) = 0;

        virtual void DrawIndexedInstanced(
            uint32_t indexCount,
            uint32_t instanceCount,
            uint32_t firstIndex = 0,
            int32_t  vertexOffset = 0,
            uint32_t firstInstance = 0) = 0;

        virtual void DrawIndirect(
            const Ref<GPUBuffer>& indirectBuffer,
            uint64_t offset = 0,
            uint32_t drawCount = 1,
            uint32_t stride = sizeof(DrawIndirectCommand)) = 0;

        virtual void DrawIndexedIndirect(
            const Ref<GPUBuffer>& indirectBuffer,
            uint64_t offset = 0,
            uint32_t drawCount = 1,
            uint32_t stride = sizeof(DrawIndexedIndirectCommand)) = 0;

        // --------------------------------------------------------------------
        // 6. Compute Dispatch & Pipeline Memory Barriers
        // --------------------------------------------------------------------
        virtual void Dispatch(uint32_t groupCountX, uint32_t groupCountY = 1, uint32_t groupCountZ = 1) = 0;
        virtual void DispatchIndirect(const Ref<GPUBuffer>& indirectBuffer, uint64_t offset = 0) = 0;

        virtual void PipelineBarrier(MemoryBarrierFlags barriers) = 0;

        // --------------------------------------------------------------------
        // 7. GPU Debug Markers (RenderDoc / Nsight / PIX)
        // --------------------------------------------------------------------
        virtual void BeginDebugGroup(const std::string& name) = 0;
        virtual void EndDebugGroup() = 0;

        // Factory (delegates to GraphicsDevice::Get().CreateCommandBuffer)
        static Ref<RenderCommandBuffer> Create(const std::string& debugName = "");
    };
}