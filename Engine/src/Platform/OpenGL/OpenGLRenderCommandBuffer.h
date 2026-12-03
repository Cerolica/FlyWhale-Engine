#pragma once

#pragma once

#include <array>
#include <cstring>
#include <vector>
#include <glad/glad.h>

#include "FlyWhale/Renderer/RenderCommandBuffer.h"

namespace FlyWhale
{

    class OpenGLRenderPipeline;

    class OpenGLRenderCommandBuffer : public RenderCommandBuffer
    {
    public:
        explicit OpenGLRenderCommandBuffer(
            const std::string& debugName = "", 
            size_t pageSize = 1024 * 1024); // 1 MB default

        ~OpenGLRenderCommandBuffer() override;

        // Non-copyable (owns raw memory pages containing live C++ objects)
        OpenGLRenderCommandBuffer(const OpenGLRenderCommandBuffer&) = delete;
        OpenGLRenderCommandBuffer& operator=(const OpenGLRenderCommandBuffer&) = delete;

        // 1. Recording Lifecycle
        virtual void Begin()   override;
        virtual void End()     override;
        virtual void Execute() override;

        virtual const std::string& GetDebugName() const override { return m_DebugName; }

        // 2. Render Pass Scope & Dynamic Viewport / Scissor
        virtual void BeginRenderPass(const Ref<RenderPass>& renderPass) override;
        virtual void EndRenderPass() override;

        virtual void SetViewport(
            uint32_t x, 
            uint32_t y, 
            uint32_t width, 
            uint32_t height, 
            float minDepth = 0.0f, 
            float maxDepth = 1.0f) override;
        virtual void SetScissor(
            uint32_t x, 
            uint32_t y, 
            uint32_t width, 
            uint32_t height) override;
        virtual void DisableScissor() override;

        // 3. Pipeline, Descriptor Sets, Materials & Push Constants
        virtual void BindPipeline(const Ref<RenderPipeline>& pipeline) override;
        virtual void BindMaterial(const Ref<Material>& material) override;
        virtual void BindShaderResourceSet(
            uint32_t setIndex,
            const Ref<ShaderResourceSet>& resourceSet) override;
        virtual void PushConstants(
            ShaderStage stage, 
            uint32_t offset, 
            uint32_t size, 
            const void* data) override;

        // 4. Unified Vertex & Index Buffer Bindings
        virtual void BindVertexBuffer(
            const Ref<GPUBuffer>& vertexBuffer,
            uint32_t bindingSlot,
            uint64_t offset) override;
        virtual void BindIndexBuffer(
            const Ref<GPUBuffer>& indexBuffer, 
            IndexType indexType,
            uint64_t offset) override;

        // 5. Direct, Instanced & GPU-Driven Indirect Draw Commands
        virtual void Draw(uint32_t vertexCount, uint32_t firstVertex = 0) override;
        virtual void DrawIndexed(
            uint32_t indexCount, 
            uint32_t firstIndex = 0, 
            int32_t vertexOffset = 0) override;
        virtual void DrawInstanced(
            uint32_t vertexCount, 
            uint32_t instanceCount,
            uint32_t firstVertex = 0, 
            uint32_t firstInstance = 0) override;
        virtual void DrawIndexedInstanced(
            uint32_t indexCount, 
            uint32_t instanceCount,
            uint32_t firstIndex = 0, int32_t vertexOffset = 0,
            uint32_t firstInstance = 0) override;
        virtual void DrawIndirect(
            const Ref<GPUBuffer>& indirectBuffer, 
            uint64_t offset = 0,
            uint32_t drawCount = 1, 
            uint32_t stride = sizeof(DrawIndirectCommand)) override;
        virtual void DrawIndexedIndirect(
            const Ref<GPUBuffer>& indirectBuffer, 
            uint64_t offset = 0,
            uint32_t drawCount = 1, 
            uint32_t stride = sizeof(DrawIndexedIndirectCommand)) override;

        // 6. Compute Dispatch & Pipeline Memory Barriers
        virtual void Dispatch(
            uint32_t groupCountX, 
            uint32_t groupCountY = 1, 
            uint32_t groupCountZ = 1) override;
        virtual void DispatchIndirect(
            const Ref<GPUBuffer>& indirectBuffer, 
            uint64_t offset = 0) override;
        virtual void PipelineBarrier(MemoryBarrierFlags barriers) override;

        // 7. GPU Debug Markers
        virtual void BeginDebugGroup(const std::string& name) override;
        virtual void EndDebugGroup() override;

    private:
        uint32_t GetActiveRenderTargetHeight() const;
        void     FlushPushConstantsIfDirty();

        // execute == true  -> invoke lambda, then destroy it
        // execute == false -> destroy lambda only (cleanup without running GL calls)
        using RenderCommandFn = void(*)(void* ptr, bool execute);

        struct CommandHeader
        {
            RenderCommandFn ExecuteAndDestroy; // 8 bytes
            uint64_t AlignedPayloadSize;       // 8 bytes
        };
        static_assert(sizeof(CommandHeader) == 16, "CommandHeader must be 16 bytes for alignment!");
        static_assert(alignof(CommandHeader) <= 16, "CommandHeader alignment must not exceed 16 bytes!");

        struct CommandPage
        {
            uint8_t* Data = nullptr;
            size_t   Capacity = 0;
            size_t   Offset = 0;         // Current write cursor in bytes
            uint32_t CommandCount = 0; // Commands recorded in this page
        };

        static constexpr size_t kAlignment = 16;
        static constexpr uint32_t kMaxPushConstantBytes      = 128;
        static constexpr uint32_t kPushConstantUBOBinding    = 15; // Reserved slot in Object range (12..15)

        static constexpr size_t AlignUp(size_t size, size_t alignment)
        {
            return (size + (alignment - 1)) & ~(alignment - 1);
        }

        template<typename FuncT>
        void Record(FuncT&& func)
        {
            using DecayedFuncT = std::decay_t<FuncT>;

            // Ensure the lambda's alignment requirement doesn't exceed our 16-byte 
            // guarantee
            static_assert(alignof(DecayedFuncT) <= kAlignment,
                "Recorded command lambda requires stricter alignment than 16 bytes!");

            FW_CORE_ASSERT(
                m_IsRecording, 
                "Cannot record commands outside Begin()/End()!");

            RenderCommandFn renderCmdFn = [](void* ptr, bool execute) 
            {
                auto pFunc = static_cast<DecayedFuncT*>(ptr);
                if (execute)
                    (*pFunc)();
                pFunc->~DecayedFuncT();
            };

            void* storage = Allocate(
                renderCmdFn, 
                static_cast<uint32_t>(sizeof(DecayedFuncT)));
            new (storage) DecayedFuncT(std::forward<FuncT>(func));
        }

        void*        Allocate(RenderCommandFn fn, uint32_t payloadSize);
        CommandPage& AcquireNextPage(size_t minimumRequiredBytes);
        void         DestroyUnsubmittedCommands();

    private:
        std::string m_DebugName;

        // 16-byte aligned paged linear command arena
        size_t                   m_DefaultPageSize        = 1024 * 1024;
        std::vector<CommandPage> m_Pages;
        size_t                   m_ActivePageIndex        = 0;
        bool                     m_HasUnsubmittedCommands = false;
        bool                     m_IsRecording            = false;

        // Replay state cache (eliminates redundant OpenGL state calls between 
        // consecutive draws)
        Ref<RenderPass>           m_ActiveRenderPass;
        Ref<OpenGLRenderPipeline> m_BoundPipeline;
        GLuint                    m_BoundVAO               = 0;
        GLenum                    m_ActiveTopology         = GL_TRIANGLES;

        Ref<GPUBuffer>            m_BoundIndexBuffer;
        IndexType                 m_BoundIndexType         = IndexType::UInt32;
        uint64_t                  m_BoundIndexByteOffset   = 0;

        // CPU-side staging buffer for OpenGL push-constant emulation
        std::array<uint8_t, kMaxPushConstantBytes> m_PushConstantStaging = {};
        uint32_t                                   m_PushConstantHighWater = 0;
        bool                                       m_PushConstantsDirty    = false;
    };
}