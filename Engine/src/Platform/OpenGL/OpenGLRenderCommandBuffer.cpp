#include "fwpch.h"
#include "OpenGLRenderCommandBuffer.h"

#include "FlyWhale/Core/Application.h"
#include "FlyWhale/Renderer/GraphicsDevice.h"
#include "Platform/OpenGL/OpenGLGPUBuffer.h"
#include "Platform/OpenGL/OpenGLRenderPipeline.h"
#include "Platform/OpenGL/OpenGLShaderResourceSet.h"

namespace FlyWhale
{

    namespace
    {
        GLbitfield MemoryBarrierFlagsToGL(MemoryBarrierFlags flags)
        {
            if (flags == MemoryBarrierFlags::All)
                return GL_ALL_BARRIER_BITS;

            GLbitfield glFlags = 0;
            if (HasFlag(flags, MemoryBarrierFlags::VertexAttributeFetch)) glFlags |= GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT;
            if (HasFlag(flags, MemoryBarrierFlags::IndexFetch))           glFlags |= GL_ELEMENT_ARRAY_BARRIER_BIT;
            if (HasFlag(flags, MemoryBarrierFlags::UniformFetch))         glFlags |= GL_UNIFORM_BARRIER_BIT;
            if (HasFlag(flags, MemoryBarrierFlags::ShaderStorage))        glFlags |= GL_SHADER_STORAGE_BARRIER_BIT;
            if (HasFlag(flags, MemoryBarrierFlags::IndirectCommand))      glFlags |= GL_COMMAND_BARRIER_BIT;
            if (HasFlag(flags, MemoryBarrierFlags::TextureFetch))         glFlags |= GL_TEXTURE_FETCH_BARRIER_BIT;
            if (HasFlag(flags, MemoryBarrierFlags::ImageAccess))          glFlags |= GL_SHADER_IMAGE_ACCESS_BARRIER_BIT;
            if (HasFlag(flags, MemoryBarrierFlags::Framebuffer))          glFlags |= GL_FRAMEBUFFER_BARRIER_BIT;
            if (HasFlag(flags, MemoryBarrierFlags::BufferUpdate))         glFlags |= GL_BUFFER_UPDATE_BARRIER_BIT;
            return glFlags;
        }
    }

    static GLenum ShaderDataTypeToOpenGLBaseType(ShaderDataType type)
    {
        switch (type)
        {
            case ShaderDataType::Float:   return GL_FLOAT;
            case ShaderDataType::Float2:  return GL_FLOAT;
            case ShaderDataType::Float3:  return GL_FLOAT;
            case ShaderDataType::Float4:  return GL_FLOAT;
            case ShaderDataType::Mat3:    return GL_FLOAT;
            case ShaderDataType::Mat4:    return GL_FLOAT;
            case ShaderDataType::Int:     return GL_INT;
            case ShaderDataType::Int2:    return GL_INT;
            case ShaderDataType::Int3:    return GL_INT;
            case ShaderDataType::Int4:    return GL_INT;
            case ShaderDataType::Bool:    return GL_BOOL;
        }
        FW_CORE_ASSERT(false, "Unknown ShaderDataType!");
        return 0;
    }

    OpenGLRenderCommandBuffer::OpenGLRenderCommandBuffer(
        const std::string& debugName, 
        size_t pageSize)
        : m_DebugName(debugName)
        , m_DefaultPageSize(AlignUp(std::max<size_t>(pageSize, 64 * 1024), kAlignment))
    {
        // Pre-allocate the first 1 MB page upfront so normal frames do zero allocations
        CommandPage initialPage;
        initialPage.Data = 
            static_cast<uint8_t*>(::operator new(
                m_DefaultPageSize, 
                std::align_val_t{ kAlignment}));
        initialPage.Capacity = m_DefaultPageSize;
        m_Pages.push_back(initialPage);
    }

    OpenGLRenderCommandBuffer::~OpenGLRenderCommandBuffer()
    {
        // Safely run destructors of any recorded lambdas if Submit() was never called
        DestroyUnsubmittedCommands();

        for  (CommandPage& page : m_Pages)
        {
            ::operator delete(page.Data, std::align_val_t{ kAlignment });
        }
        m_Pages.clear();
    }

    void OpenGLRenderCommandBuffer::Begin()
    {
        FW_PROFILE_FUNCTION();
        FW_CORE_ASSERT(
            !m_IsRecording, 
            "CommandBuffer::Begin() called while already recording!");

        // If the previous frame recorded commands but never submitted them, clean them up first
        if (m_HasUnsubmittedCommands)
            DestroyUnsubmittedCommands();
        
        // O(1) reset: keep all previously allocated pages warm in memory for reuse
        for (CommandPage& page : m_Pages)
        {
            page.Offset       = 0;
            page.CommandCount = 0;
        }

        m_ActivePageIndex = 0;
        m_IsRecording     = true;
    }

    void OpenGLRenderCommandBuffer::End()
    {
        FW_CORE_ASSERT(m_IsRecording, "CommandBuffer::End() called without Begin()!");
        m_IsRecording = false;
    }

    void* OpenGLRenderCommandBuffer::Allocate(RenderCommandFn fn, uint32_t payloadSize)
    {
        const size_t alignedPayloadSize = AlignUp(payloadSize, kAlignment);
        const size_t totalNeeded = sizeof(CommandHeader) + alignedPayloadSize;

        CommandPage* page = &m_Pages[m_ActivePageIndex];
        // If this command won't fit in the current page, move to (or allocate) the next page
        if (page->Offset + totalNeeded > page->Capacity)
            page = &AcquireNextPage(totalNeeded);

        // Write the 16-byte aligned header
        uint8_t* writePtr = page->Data + page->Offset;
        auto* header = reinterpret_cast<CommandHeader*>(writePtr);
        header->ExecuteAndDestroy = fn;
        header->AlignedPayloadSize = static_cast<uint64_t>(alignedPayloadSize);

        // Payload starts immediately after the 16-byte header (strictly 16-byte aligned)
        void* payloadStorage = writePtr + sizeof(CommandHeader);
        page->Offset += totalNeeded;
        page->CommandCount++;
        m_HasUnsubmittedCommands = true;

        return payloadStorage;
    }

    OpenGLRenderCommandBuffer::CommandPage&
    OpenGLRenderCommandBuffer::AcquireNextPage(size_t minimumRequiredBytes)
    {
        // Check if already have a warm, pre-allocated next page that is large enough
        while (m_ActivePageIndex + 1 < m_Pages.size())
        {
            m_ActivePageIndex++;
            CommandPage& nextPage = m_Pages[m_ActivePageIndex];
            if (nextPage.Capacity >= minimumRequiredBytes)
            {
                nextPage.Offset       = 0;
                nextPage.CommandCount = 0;
                return nextPage;
            }
        }    
        
        // Otherwise, allocate a new page (at least 1 MB, or larger if a single command is huge)
        const size_t newCapacity = AlignUp(
            std::max(m_DefaultPageSize, minimumRequiredBytes), 
            kAlignment);

        CommandPage newPage;
        newPage.Data         = static_cast<uint8_t*>(::operator new(
            newCapacity, 
            std::align_val_t{ kAlignment }));
        newPage.Capacity     = newCapacity;
        newPage.Offset       = 0;
        newPage.CommandCount = 0;

        m_Pages.push_back(newPage);
        m_ActivePageIndex = m_Pages.size() - 1;
        return m_Pages.back();
    }

    void OpenGLRenderCommandBuffer::Execute()
    {   
        FW_PROFILE_FUNCTION();
        FW_CORE_ASSERT(
            !m_IsRecording, 
            "Cannot Submit() a command buffer that is still recording! Call End() "
            "first.");

        for (size_t pageIndex = 0; pageIndex <= m_ActivePageIndex; ++pageIndex)
        {
            CommandPage& page = m_Pages[pageIndex];
            uint8_t* ptr = page.Data;

            for (uint32_t i = 0; i < page.CommandCount; i++)
            {
                const auto* header = reinterpret_cast<const CommandHeader*>(ptr);
                ptr += sizeof(CommandHeader);

                // Execute the lambda AND run its destructor
                header->ExecuteAndDestroy(ptr, true);

                // Jump to the next 16-byte aligned CommandHeader
                ptr += header->AlignedPayloadSize;
            }

            page.Offset       = 0;
            page.CommandCount = 0;
        }

        m_ActivePageIndex        = 0;
        m_HasUnsubmittedCommands = false;
    }

    void OpenGLRenderCommandBuffer::DestroyUnsubmittedCommands()
    {
        if (!m_HasUnsubmittedCommands) 
            return;
        
        for (size_t pageIndex = 0; pageIndex <= m_ActivePageIndex; ++pageIndex)
        {
            CommandPage& page = m_Pages[pageIndex];
            uint8_t* ptr      = page.Data;

            for (uint32_t i = 0; i < page.CommandCount; ++i)
            {
                const auto* header = reinterpret_cast<const CommandHeader*>(ptr);
                ptr += sizeof(CommandHeader);

                // Destroy captured resources WITHOUT executing OpenGL calls
                header->ExecuteAndDestroy(ptr, false);

                ptr += header->AlignedPayloadSize;
            }

            page.Offset       = 0;
            page.CommandCount = 0;
        }

        m_ActivePageIndex        = 0;
        m_HasUnsubmittedCommands = false;
    }

    // ------------------------------------------------------------------------
    // Render Pass Scope & Dynamic Viewport / Scissor
    // ------------------------------------------------------------------------
    void OpenGLRenderCommandBuffer::BeginRenderPass(const Ref<RenderPass>& renderPass)
    {
        FW_CORE_ASSERT(
            renderPass != nullptr, 
            "BeginRenderPass requires a valid RenderPass!");

        Record([this, renderPass]()
        {
            m_ActiveRenderPass = renderPass;
            const auto& spec = renderPass->GetSpecification();

            uint32_t targetWidth = 0;;
            uint32_t targetHeight = 0;

            if (spec.TargetFramebuffer)
            {
                spec.TargetFramebuffer->Bind();
                targetWidth  = spec.TargetFramebuffer->GetSpecification().Width;
                targetHeight = spec.TargetFramebuffer->GetSpecification().Height;
            }
            else
            {
                // Default swapchain backbuffer
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
                targetWidth  = Application::Get().GetWindow().GetWidth();
                targetHeight = Application::Get().GetWindow().GetHeight();
            }

            // Reset scissor and set default full-target viewport (depth/blend/cull 
            // belong to RenderPipeline!)
            glDisable(GL_SCISSOR_TEST);
            glViewport(
                0, 
                0, 
                static_cast<GLsizei>(targetWidth), 
                static_cast<GLsizei>(targetHeight));

            GLbitfield clearMask = 0;
            if (spec.ColorLoadOp == AttachmentLoadOp::Clear)
            {
                glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
                glClearColor(
                    spec.ClearColor.r, 
                    spec.ClearColor.g, 
                    spec.ClearColor.b, 
                    spec.ClearColor.a);
                clearMask |= GL_COLOR_BUFFER_BIT;
            }
            if (spec.DepthLoadOp == AttachmentLoadOp::Clear)
            {
                // glClear respects glDepthMask; ensure depth writes are enabled before
                // clearing
                glDepthMask(GL_TRUE);
                glClearDepth(spec.ClearDepth);
                clearMask |= GL_DEPTH_BUFFER_BIT;
            }

            if (clearMask != 0)
                glClear(clearMask);
        });
    }

    void OpenGLRenderCommandBuffer::EndRenderPass()
    {
        Record([this]()
        {
            glDisable(GL_SCISSOR_TEST);

            if (m_ActiveRenderPass && 
                m_ActiveRenderPass->GetSpecification().TargetFramebuffer)
                m_ActiveRenderPass->GetSpecification().TargetFramebuffer->Unbind();

            m_ActiveRenderPass = nullptr;
            m_BoundPipeline    = nullptr;
            m_BoundVAO         = 0;
            m_BoundIndexBuffer = nullptr;
        });
    }

    uint32_t OpenGLRenderCommandBuffer::GetActiveRenderTargetHeight() const
    {
        if (m_ActiveRenderPass)
        {
            const auto& spec = m_ActiveRenderPass->GetSpecification();
            if (spec.TargetFramebuffer)
                return spec.TargetFramebuffer->GetSpecification().Height;
        }
        // Fallback to the main window / swapchain height
        return Application::Get().GetWindow().GetHeight();
    }

    void OpenGLRenderCommandBuffer::SetViewport(
        uint32_t x, 
        uint32_t y, 
        uint32_t width, 
        uint32_t height, 
        float minDepth, 
        float maxDepth)
    {
        Record([this, x, y, width, height, minDepth, maxDepth]()
        {
            // Flip Y from top-left engine coordinates (Vulkan/DX12 convention) to 
            // bottom-left OpenGL coordinates
            const float targetHeight = static_cast<float>(GetActiveRenderTargetHeight());
            const float glY          = targetHeight - (y + height);

            glViewport(
                static_cast<GLint>(x),
                static_cast<GLint>(glY),
                static_cast<GLsizei>(width),
                static_cast<GLsizei>(height));
            glDepthRangef(minDepth, maxDepth);
        });
    }

    void OpenGLRenderCommandBuffer::SetScissor(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
    {
        Record([this, x, y, width, height]()
        {
            const uint32_t targetHeight = GetActiveRenderTargetHeight();
            const int32_t  glY          = static_cast<int32_t>(targetHeight) - static_cast<int32_t>(y + height);

            glEnable(GL_SCISSOR_TEST);
            glScissor(static_cast<GLint>(x), glY, static_cast<GLsizei>(width), static_cast<GLsizei>(height));
        });
    }

    void OpenGLRenderCommandBuffer::DisableScissor()
    {
        Record([]()
        {
            glDisable(GL_SCISSOR_TEST);
        });
    }

    // ------------------------------------------------------------------------
    // Pipeline, Descriptor Sets, Materials & Push Constants
    // ------------------------------------------------------------------------
    void OpenGLRenderCommandBuffer::BindPipeline(const Ref<RenderPipeline>& pipeline)
    {
        FW_CORE_ASSERT(pipeline != nullptr, "Cannot bind null RenderPipeline!");

        Record([this, pipeline]()
        {
            auto glPipeline = std::static_pointer_cast<OpenGLRenderPipeline>(pipeline);
            if (m_BoundPipeline == glPipeline)
                return;

            m_BoundPipeline  = glPipeline;
            m_BoundVAO       = glPipeline->GetVertexArrayID();
            m_ActiveTopology = glPipeline->GetGLTopology();

            glPipeline->Bind();
        });
    }

    void OpenGLRenderCommandBuffer::BindMaterial(const Ref<Material>& material)
    {
        FW_CORE_ASSERT(material != nullptr, "Cannot bind null Material!");

        Record([material]()
        {
            material->Bind();
        });
    }

    void OpenGLRenderCommandBuffer::BindShaderResourceSet(
        uint32_t setIndex,
        const Ref<ShaderResourceSet>& resourceSet)
    {
        FW_CORE_ASSERT(resourceSet != nullptr, "Cannot bind null ShaderResourceSet!");

        Record([setIndex, resourceSet]()
        {
            auto glSet = std::static_pointer_cast<OpenGLShaderResourceSet>(resourceSet);
            glSet->Bind(setIndex);
        });
    }

    void OpenGLRenderCommandBuffer::PushConstants(
        ShaderStage /*stage*/, 
        uint32_t offset, 
        uint32_t size, 
        const void* data)
    {
        FW_CORE_ASSERT(
            data != nullptr && size > 0, 
            "PushConstants requires valid non-empty data!");
        FW_CORE_ASSERT(
            offset + size <= kMaxPushConstantBytes,
            "PushConstants out of range (offset={0}, size={1}, max={2})!", 
            offset, size, kMaxPushConstantBytes);

        // Copy raw bytes inline into the command buffer's 16-byte aligned page (ZERO heap allocations!)
        struct PushConstantPayload
        {
            uint32_t Offset;
            uint32_t Size;
            uint8_t  Bytes[kMaxPushConstantBytes];
        };

        PushConstantPayload payload{};
        payload.Offset = offset;
        payload.Size   = size;
        std::memcpy(payload.Bytes, data, size);

        Record([this, payload]()
        {
            std::memcpy(m_PushConstantStaging.data() + payload.Offset, payload.Bytes, payload.Size);
            m_PushConstantHighWater = std::max(m_PushConstantHighWater, payload.Offset + payload.Size);
            m_PushConstantsDirty    = true;
        });
    }

    void OpenGLRenderCommandBuffer::FlushPushConstantsIfDirty()
    {
        if (!m_PushConstantsDirty || m_PushConstantHighWater == 0)
            return;

        // Sub-allocate an aligned slice from GraphicsDevice's per-frame ring UBO and 
        // bind to slot 15
        BufferAllocation slice = 
            GraphicsDevice::Get().AllocateDynamicUniform(m_PushConstantHighWater);
        if (slice.IsValid())
        {
            std::memcpy(
                slice.MappedData, 
                m_PushConstantStaging.data(), 
                m_PushConstantHighWater);
            auto glBuffer = std::static_pointer_cast<OpenGLGPUBuffer>(slice.Buffer);
            glBindBufferRange(
                GL_UNIFORM_BUFFER,
                kPushConstantUBOBinding,
                glBuffer->GetRendererID(),
                static_cast<GLintptr>(slice.Offset),
                static_cast<GLsizeiptr>(slice.Size)
            );
        }

        m_PushConstantsDirty = false;
    }

    // ------------------------------------------------------------------------
    // Unified Vertex & Index Buffer Bindings (DSA VAO Slot Binding)
    // ------------------------------------------------------------------------
    void OpenGLRenderCommandBuffer::BindVertexBuffer(
        const Ref<GPUBuffer>& vertexBuffer,
        uint32_t bindingSlot,
        uint64_t offset)
    {
        FW_CORE_ASSERT(
            vertexBuffer != nullptr, 
            "Cannot bind null vertex GPUBuffer!");
        FW_CORE_ASSERT(
            HasFlag(vertexBuffer->GetUsage(), BufferUsage::Vertex),
            "Buffer '{0}' was not created with BufferUsage::Vertex!", 
            vertexBuffer->GetDebugName());

        Record([this, vertexBuffer, bindingSlot, offset]()
        {
            FW_CORE_ASSERT(m_BoundPipeline != nullptr && m_BoundVAO != 0,
                "BindPipeline() must be called before BindVertexBuffer()!");

            auto glBuffer = std::static_pointer_cast<OpenGLGPUBuffer>(vertexBuffer);
            const uint32_t stride = (vertexBuffer->GetStride() > 0)
                ? vertexBuffer->GetStride()
                : m_BoundPipeline->GetBindingStride(bindingSlot);

            // Single DSA call attaches the buffer to the VAO slot without touching 
            // attribute formats
            glVertexArrayVertexBuffer(
                m_BoundVAO,
                bindingSlot,
                glBuffer->GetRendererID(),
                static_cast<GLintptr>(offset),
                static_cast<GLsizei>(stride)
            );
        });
    }

    void OpenGLRenderCommandBuffer::BindIndexBuffer(
        const Ref<GPUBuffer>& indexBuffer,
        IndexType indexType,
        uint64_t offset)
    {
        FW_CORE_ASSERT(indexBuffer != nullptr, "Cannot bind null index GPUBuffer!");
        FW_CORE_ASSERT(HasFlag(indexBuffer->GetUsage(), BufferUsage::Index),
            "Buffer '{0}' was not created with BufferUsage::Index!", indexBuffer->GetDebugName());

        Record([this, indexBuffer, indexType, offset]()
        {
            FW_CORE_ASSERT(m_BoundPipeline != nullptr && m_BoundVAO != 0,
                "BindPipeline() must be called before BindIndexBuffer()!");

            m_BoundIndexBuffer     = indexBuffer;
            m_BoundIndexType       = indexType;
            m_BoundIndexByteOffset = offset;

            auto glBuffer = std::static_pointer_cast<OpenGLGPUBuffer>(indexBuffer);
            glVertexArrayElementBuffer(m_BoundVAO, glBuffer->GetRendererID());
        });
    }

    // ------------------------------------------------------------------------
    // Direct, Instanced & GPU-Driven Indirect Draw Commands
    // ------------------------------------------------------------------------
    void OpenGLRenderCommandBuffer::Draw(uint32_t vertexCount, uint32_t firstVertex)
    {
        Record([this, vertexCount, firstVertex]()
        {
            FW_CORE_ASSERT(
                m_BoundPipeline != nullptr, 
                "BindPipeline() must be called before Draw()!");
            FlushPushConstantsIfDirty();

            glDrawArrays(
                m_ActiveTopology,
                static_cast<GLint>(firstVertex),
                static_cast<GLsizei>(vertexCount)
            );
        });
    }

    void OpenGLRenderCommandBuffer::DrawIndexed(
        uint32_t indexCount, 
        uint32_t firstIndex, 
        int32_t vertexOffset)
    {
        Record([this, indexCount, firstIndex, vertexOffset]()
        {
            FW_CORE_ASSERT(
                m_BoundPipeline != nullptr, 
                "BindPipeline() must be called before DrawIndexed()!");
            FW_CORE_ASSERT(
                m_BoundIndexBuffer != nullptr, 
                "BindIndexBuffer() must be called before DrawIndexed()!");
            FlushPushConstantsIfDirty();

            const uint32_t indexStride = GetIndexTypeSize(m_BoundIndexType);
            const GLenum   glIndexType = (m_BoundIndexType == IndexType::UInt16) 
                ? GL_UNSIGNED_SHORT 
                : GL_UNSIGNED_INT;
            const uint32_t count = (indexCount > 0)
                ? indexCount
                : static_cast<uint32_t>(
                    (m_BoundIndexBuffer->GetSize() - m_BoundIndexByteOffset) / indexStride);

            const uintptr_t byteOffset = 
                static_cast<uintptr_t>(
                    m_BoundIndexByteOffset + static_cast<uint64_t>(firstIndex) * indexStride);
            const void* indexPtr = reinterpret_cast<const void*>(byteOffset);

            if (vertexOffset == 0)
            {
                glDrawElements(
                    m_ActiveTopology, 
                    static_cast<GLsizei>(count), 
                    glIndexType, 
                    indexPtr);
            }
            else
            {
                glDrawElementsBaseVertex(
                    m_ActiveTopology,
                    static_cast<GLsizei>(count),
                    glIndexType,
                    indexPtr,
                    vertexOffset
                );
            }
        });
    }

    void OpenGLRenderCommandBuffer::DrawInstanced(
        uint32_t vertexCount, 
        uint32_t instanceCount,
        uint32_t firstVertex, 
        uint32_t firstInstance)
    {
        Record([this, vertexCount, instanceCount, firstVertex, firstInstance]()
        {
            FW_CORE_ASSERT(
                m_BoundPipeline != nullptr, 
                "BindPipeline() must be called before DrawInstanced()!");
            FlushPushConstantsIfDirty();

            glDrawArraysInstancedBaseInstance(
                m_ActiveTopology,
                static_cast<GLint>(firstVertex),
                static_cast<GLsizei>(vertexCount),
                static_cast<GLsizei>(instanceCount),
                firstInstance
            );
        });
    }

    void OpenGLRenderCommandBuffer::DrawIndexedInstanced(
        uint32_t indexCount, 
        uint32_t instanceCount,
        uint32_t firstIndex, 
        int32_t vertexOffset,
        uint32_t firstInstance)
    {
        Record([this, indexCount, instanceCount, 
                firstIndex, vertexOffset, firstInstance]()
        {
            FW_CORE_ASSERT(
                m_BoundPipeline != nullptr, 
                "BindPipeline() must be called before DrawIndexedInstanced()!");
            FW_CORE_ASSERT(
                m_BoundIndexBuffer != nullptr, 
                "BindIndexBuffer() must be called before DrawIndexedInstanced()!");
            FlushPushConstantsIfDirty();

            const uint32_t indexStride = GetIndexTypeSize(m_BoundIndexType);
            const GLenum   glIndexType = (m_BoundIndexType == IndexType::UInt16) 
                ? GL_UNSIGNED_SHORT 
                : GL_UNSIGNED_INT;
            const uintptr_t byteOffset = static_cast<uintptr_t>(
                m_BoundIndexByteOffset + 
                static_cast<uint64_t>(firstIndex) * indexStride);
            const void* indexPtr = reinterpret_cast<const void*>(byteOffset);

            glDrawElementsInstancedBaseVertexBaseInstance(
                m_ActiveTopology,
                static_cast<GLsizei>(indexCount),
                glIndexType,
                indexPtr,
                static_cast<GLsizei>(instanceCount),
                vertexOffset,
                firstInstance
            );
        });
    }

    void OpenGLRenderCommandBuffer::DrawIndirect(
        const Ref<GPUBuffer>& indirectBuffer, 
        uint64_t offset,
        uint32_t drawCount, 
        uint32_t stride)
    {
        FW_CORE_ASSERT(
            indirectBuffer != nullptr, 
            "DrawIndirect requires a valid indirect GPUBuffer!");
        FW_CORE_ASSERT(
            HasFlag(indirectBuffer->GetUsage(), BufferUsage::Indirect),
            "Buffer '{0}' was not created with BufferUsage::Indirect!", 
            indirectBuffer->GetDebugName());

        Record([this, indirectBuffer, offset, drawCount, stride]()
        {
            FW_CORE_ASSERT(
                m_BoundPipeline != nullptr, 
                "BindPipeline() must be called before DrawIndirect()!");
            FlushPushConstantsIfDirty();

            auto glIndirect = std::static_pointer_cast<OpenGLGPUBuffer>(indirectBuffer);
            glBindBuffer(GL_DRAW_INDIRECT_BUFFER, glIndirect->GetRendererID());

            glMultiDrawArraysIndirect(
                m_ActiveTopology,
                reinterpret_cast<const void*>(static_cast<uintptr_t>(offset)),
                static_cast<GLsizei>(drawCount),
                static_cast<GLsizei>(stride)
            );
        });
    }

    void OpenGLRenderCommandBuffer::DrawIndexedIndirect(
        const Ref<GPUBuffer>& indirectBuffer, 
        uint64_t offset,
        uint32_t drawCount, 
        uint32_t stride)
    {
        FW_CORE_ASSERT(
            indirectBuffer != nullptr, 
            "DrawIndexedIndirect requires a valid indirect GPUBuffer!");
        FW_CORE_ASSERT(
            HasFlag(indirectBuffer->GetUsage(), BufferUsage::Indirect),
            "Buffer '{0}' was not created with BufferUsage::Indirect!", 
            indirectBuffer->GetDebugName());

        Record([this, indirectBuffer, offset, drawCount, stride]()
        {
            FW_CORE_ASSERT(
                m_BoundPipeline != nullptr, 
                "BindPipeline() must be called before DrawIndexedIndirect()!");
            FW_CORE_ASSERT(
                m_BoundIndexBuffer != nullptr, 
                "BindIndexBuffer() must be called before DrawIndexedIndirect()!");
            FlushPushConstantsIfDirty();

            const GLenum glIndexType = (m_BoundIndexType == IndexType::UInt16) 
                ? GL_UNSIGNED_SHORT 
                : GL_UNSIGNED_INT;
            auto glIndirect = std::static_pointer_cast<OpenGLGPUBuffer>(indirectBuffer);
            glBindBuffer(GL_DRAW_INDIRECT_BUFFER, glIndirect->GetRendererID());

            glMultiDrawElementsIndirect(
                m_ActiveTopology,
                glIndexType,
                reinterpret_cast<const void*>(static_cast<uintptr_t>(offset)),
                static_cast<GLsizei>(drawCount),
                static_cast<GLsizei>(stride)
            );
        });
    }

    // ------------------------------------------------------------------------
    // Compute Dispatch & Pipeline Memory Barriers
    // ------------------------------------------------------------------------
    void OpenGLRenderCommandBuffer::Dispatch(
        uint32_t groupCountX, 
        uint32_t groupCountY, 
        uint32_t groupCountZ)
    {
        Record([this, groupCountX, groupCountY, groupCountZ]()
        {
            FlushPushConstantsIfDirty();
            glDispatchCompute(groupCountX, groupCountY, groupCountZ);
        });
    }

    void OpenGLRenderCommandBuffer::DispatchIndirect(
        const Ref<GPUBuffer>& indirectBuffer, 
        uint64_t offset)
    {
        FW_CORE_ASSERT(
            indirectBuffer != nullptr, 
            "DispatchIndirect requires a valid indirect GPUBuffer!");
        FW_CORE_ASSERT(
            HasFlag(indirectBuffer->GetUsage(), BufferUsage::Indirect),
            "Buffer '{0}' was not created with BufferUsage::Indirect!", 
            indirectBuffer->GetDebugName());

        Record([this, indirectBuffer, offset]()
        {
            FlushPushConstantsIfDirty();
            auto glIndirect = std::static_pointer_cast<OpenGLGPUBuffer>(indirectBuffer);
            glBindBuffer(GL_DISPATCH_INDIRECT_BUFFER, glIndirect->GetRendererID());
            glDispatchComputeIndirect(static_cast<GLintptr>(offset));
        });
    }

    void OpenGLRenderCommandBuffer::PipelineBarrier(MemoryBarrierFlags barriers)
    {
        Record([barriers]()
        {
            const GLbitfield glBarriers = MemoryBarrierFlagsToGL(barriers);
            if (glBarriers != 0)
                glMemoryBarrier(glBarriers);
        });
    }

    // ------------------------------------------------------------------------
    // GPU Debug Markers
    // ------------------------------------------------------------------------
    void OpenGLRenderCommandBuffer::BeginDebugGroup(const std::string& name)
    {
        Record([name]()
        {
            if (glPushDebugGroup != nullptr)
                glPushDebugGroup(
                    GL_DEBUG_SOURCE_APPLICATION, 
                    0, 
                    static_cast<GLsizei>(name.size()), 
                    name.c_str());
        });
    }

    void OpenGLRenderCommandBuffer::EndDebugGroup()
    {
        Record([]()
        {
            if (glPopDebugGroup != nullptr)
                glPopDebugGroup();
        });
    }
}