#pragma once

#include "FlyWhale/Renderer/RenderCommandBuffer.h"

#include <string>
#include <cstdint>

namespace FlyWhale
{
    class OpenGLRenderCommandBuffer : public RenderCommandBuffer
    {
    public:
        explicit OpenGLRenderCommandBuffer(size_t pageSize = 1024 * 1024); // 1 MB default

        //OpenGLRenderCommandBuffer(const std::string& debugName = "", uint32_t bufferSize = 1024 * 1024); // 1 MB default
        ~OpenGLRenderCommandBuffer() override;

        // Non-copyable (owns raw memory pages containing live C++ objects)
        OpenGLRenderCommandBuffer(const OpenGLRenderCommandBuffer&) = delete;
        OpenGLRenderCommandBuffer& operator=(const OpenGLRenderCommandBuffer&) = delete;

        virtual void Begin() override;
        virtual void End() override;
        virtual void Submit() override;

        virtual void BeginRenderPass(const Ref<RenderPass>& renderPass) override;
        virtual void EndRenderPass() override;

        virtual void SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height) override;
        virtual void SetScissor(uint32_t x, uint32_t y, uint32_t width, uint32_t height) override;
        virtual void DisableScissor() override;

        virtual void BindPipeline(const Ref<RenderPipeline>& pipeline) override;
        virtual void BindMaterial(const Ref<Material>& material) override;
        virtual void BindVertexBuffer(const Ref<VertexBuffer>& vertexBuffer) override;
        virtual void BindIndexBuffer(const Ref<IndexBuffer>& indexBuffer) override;
        virtual void BindShaderResourceSet(uint32_t setIndex, 
                                           const Ref<ShaderResourceSet>& resourceSet) override;

        virtual void BindUniformBuffer(const Ref<UniformBuffer>& uniformBuffer, uint32_t binding) override;
        virtual void BindUniformBufferRange(const Ref<UniformBuffer>& uniformBuffer,
                                            uint32_t binding,
                                            uint32_t offset,
                                            uint32_t size) override;
        virtual void SetUniformBufferData(const Ref<UniformBuffer>& uniformBuffer,
                                          const void* data,
                                          uint32_t size,
                                          uint32_t offset = 0) override;

        virtual void DrawIndexed(uint32_t indexCount, uint32_t firstIndex = 0, int32_t vertexOffset = 0) override;
        virtual void DrawIndexed(const Ref<RenderPipeline>& pipeline,
                                 const Ref<VertexBuffer>& vertexBuffer,
                                 const Ref<IndexBuffer>& indexBuffer,
                                 uint32_t indexCount = 0,
                                 uint32_t baseVertex = 0) override;

    private:
        uint32_t GetActiveRenderTargetHeight() const;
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
            size_t Capacity = 0;
            size_t Offset = 0;         // Current write cursor in bytes
            uint32_t CommandCount = 0; // Commands recorded in this page
        };

        static constexpr size_t kAlignment = 16;

        static constexpr size_t AlignUp(size_t size, size_t alignment)
        {
            return (size + (alignment - 1)) & ~(alignment - 1);
        }

        template<typename FuncT>
        void Record(FuncT&& func)
        {
            using DecayedFuncT = std::decay_t<FuncT>;

            // Ensure the lambda's alignment requirement doesn't exceed our 16-byte guarantee
            static_assert(alignof(DecayedFuncT) <= kAlignment,
                "Recorded command lambda requires stricter alignment than 16 bytes!");

            FW_CORE_ASSERT(m_IsRecording, "Cannot record commands outside Begin()/End()!");

            RenderCommandFn renderCmdFn = [](void* ptr, bool execute) 
            {
                auto pFunc = static_cast<DecayedFuncT*>(ptr);
                if (execute)
                    (*pFunc)();
                pFunc->~DecayedFuncT();
            };

            void* storage = Allocate(renderCmdFn, sizeof(DecayedFuncT));
            new (storage) DecayedFuncT(std::forward<FuncT>(func));
        }

        void* Allocate(RenderCommandFn fn, uint32_t payloadSize);
        CommandPage& AcquireNextPage(size_t minimumRequiredBytes);
        void DestroyUnsubmittedCommands();

    private:
        std::string m_DebugName;
        
        // Command Page stuff
        size_t m_DefaultPageSize;
        std::vector<CommandPage> m_Pages;
        size_t m_ActivePageIndex  = 0;
        bool m_HasUnsubmittedCommands =  false;

        uint32_t m_EnabledVertexAttribCount = 0;

        bool m_IsRecording = false;

        // Tracked state during execution
        Ref<RenderPass> m_ActiveRenderPass = nullptr;
        Ref<RenderPipeline> m_BoundPipeline;
        Ref<IndexBuffer> m_BoundIndexBuffer;

    };
}