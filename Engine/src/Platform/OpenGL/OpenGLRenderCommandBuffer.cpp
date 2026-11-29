#include "fwpch.h"
#include "OpenGLRenderCommandBuffer.h"

#include "OpenGLShaderResourceSet.h"
#include "FlyWhale/Core/Application.h"
#include "FlyWhale/Core/Buffer.h"

#include <glad/glad.h>

namespace FlyWhale
{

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

    OpenGLRenderCommandBuffer::OpenGLRenderCommandBuffer(size_t pageSize)
        : m_DefaultPageSize(AlignUp(pageSize, kAlignment))
    {
        // Pre-allocate the first 1 MB page upfront so normal frames do zero allocations
        CommandPage initialPage;
        initialPage.Data = static_cast<uint8_t*>(::operator new(m_DefaultPageSize, std::align_val_t{ kAlignment}));
        initialPage.Capacity = m_DefaultPageSize;
        m_Pages.push_back(initialPage);
    }

    /*
    OpenGLRenderCommandBuffer::OpenGLRenderCommandBuffer(const std::string& debugName, uint32_t bufferSize)
        : m_DebugName(debugName), m_CommandBufferSize(bufferSize)
    {
        m_CommandBuffer = new uint8_t[m_CommandBufferSize];
        m_CommandBufferPtr = m_CommandBuffer;
        memset(m_CommandBuffer, 0, m_CommandBufferSize);
    }
    */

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
        FW_CORE_ASSERT(!m_IsRecording, "CommandBuffer::Begin() called while already recording!");

        // If the previous frame recorded commands but never submitted them, clean them up first
        if (m_HasUnsubmittedCommands)
            DestroyUnsubmittedCommands();
        
        // O(1) reset: keep all previously allocated pages warm in memory for reuse
        for (CommandPage& page : m_Pages)
        {
            page.Offset = 0;
            page.CommandCount = 0;
        }

        m_ActivePageIndex = 0;
        m_IsRecording = true;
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
                nextPage.Offset = 0;
                nextPage.CommandCount = 0;
                return nextPage;
            }
        }    
        
        // Otherwise, allocate a new page (at least 1 MB, or larger if a single command is huge)
        const size_t newCapacity = AlignUp(std::max(m_DefaultPageSize, minimumRequiredBytes), kAlignment);

        CommandPage newPage;
        newPage.Data = static_cast<uint8_t*>(::operator new(newCapacity, std::align_val_t{ kAlignment }));
        newPage.Capacity = newCapacity;
        newPage.Offset = 0;
        newPage.CommandCount = 0;

        m_Pages.push_back(newPage);
        m_ActivePageIndex = m_Pages.size() - 1;
        return m_Pages.back();
    }

    void OpenGLRenderCommandBuffer::Submit()
    {
        FW_CORE_ASSERT(!m_IsRecording, "Cannot Submit() a command buffer that is still recording! Call End() first.");

        for (size_t pageIndex = 0; pageIndex <= m_ActivePageIndex; pageIndex++)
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

            page.Offset = 0;
            page.CommandCount = 0;
        }

        m_ActivePageIndex = 0;
        m_HasUnsubmittedCommands = false;
    }

    void OpenGLRenderCommandBuffer::DestroyUnsubmittedCommands()
    {
        if (!m_HasUnsubmittedCommands) 
            return;
        
        for (size_t pageIndex = 0; pageIndex <= m_ActivePageIndex; pageIndex++)
        {
            CommandPage& page = m_Pages[pageIndex];
            uint8_t* ptr = page.Data;

            for (uint32_t i = 0; i < page.CommandCount; i++)
            {
                const auto* header = reinterpret_cast<const CommandHeader*>(ptr);
                ptr += sizeof(CommandHeader);

                // Destroy captured resources WITHOUT executing OpenGL calls
                header->ExecuteAndDestroy(ptr, false);

                ptr += header->AlignedPayloadSize;
            }

            page.Offset = 0;
            page.CommandCount = 0;
        }

        m_ActivePageIndex = 0;
        m_HasUnsubmittedCommands = false;
    }

    void OpenGLRenderCommandBuffer::BeginRenderPass(const Ref<RenderPass>& renderPass)
    {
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
                glEnable(GL_DEPTH_TEST);
            }
            else
            {
                // Default swapchain backbuffer
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
                targetWidth  = Application::Get().GetWindow().GetWidth();
                targetHeight = Application::Get().GetWindow().GetHeight();
                glDisable(GL_DEPTH_TEST);
            }

            // Always reset viewport & scissor to the new render target's full bounds
            glDisable(GL_SCISSOR_TEST);
            glViewport(0, 0, static_cast<GLsizei>(targetWidth), static_cast<GLsizei>(targetHeight));

            GLbitfield clearMask = 0;
            if (spec.ColorLoadOp == AttachmentLoadOp::Clear)
            {
                glClearColor(spec.ClearColor.r, spec.ClearColor.g, spec.ClearColor.b, spec.ClearColor.a);
                clearMask |= GL_COLOR_BUFFER_BIT;
            }
            if (spec.DepthLoadOp == AttachmentLoadOp::Clear)
            {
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
            glEnable(GL_DEPTH_TEST);

            if (m_ActiveRenderPass && m_ActiveRenderPass->GetSpecification().TargetFramebuffer)
            {
                m_ActiveRenderPass->GetSpecification().TargetFramebuffer->Unbind();
            }
            m_ActiveRenderPass = nullptr;
            m_BoundPipeline = nullptr;
            m_BoundIndexBuffer = nullptr;
        });
    }

    void OpenGLRenderCommandBuffer::SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
    {
        Record([this, x, y, width, height]()
        {
            uint32_t targetHeight = GetActiveRenderTargetHeight();
            int32_t glY = static_cast<int32_t>(targetHeight) - static_cast<int32_t>(y + height);
            glViewport(static_cast<GLint>(x), glY, static_cast<GLsizei>(width), static_cast<GLsizei>(height));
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

    void OpenGLRenderCommandBuffer::SetScissor(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
    {
        Record([this, x, y, width, height]()
        {
            uint32_t targetHeight = GetActiveRenderTargetHeight();
            int32_t glY = static_cast<int32_t>(targetHeight) - static_cast<int32_t>(y + height);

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

    void OpenGLRenderCommandBuffer::BindPipeline(const Ref<RenderPipeline>& pipeline)
    {
        Record([this, pipeline]()
        {
            m_BoundPipeline = pipeline;
            pipeline->Bind();
        });
    }

    void OpenGLRenderCommandBuffer::BindMaterial(const Ref<Material>& material)
    {
        Record([material]()
        {
            material->Bind();
        });
    }

    void OpenGLRenderCommandBuffer::BindVertexBuffer(const Ref<VertexBuffer>& vertexBuffer)
    {
        Record([this, vertexBuffer]()
        {
            vertexBuffer->Bind();

            FW_CORE_ASSERT(m_BoundPipeline, "BindPipeline must be called before BindVertexBuffer!");
            const auto& layout = m_BoundPipeline->GetSpecification().Layout;

            uint32_t index = 0;
            for (const auto& element : layout)
            {
                glEnableVertexAttribArray(index);
                glVertexAttribPointer(
                    index,
                    element.GetComponentCount(),
                    ShaderDataTypeToOpenGLBaseType(element.Type),
                    element.Normalized ? GL_TRUE : GL_FALSE,
                    layout.GetStride(),
                    reinterpret_cast<const void*>(static_cast<uintptr_t>(element.Offset))
                );
                index++;
            }

            // Disable any leftover vertex attributes from a previous pipeline (e.g., UI 12 -> 2D 5)
            for (uint32_t i = index; i < m_EnabledVertexAttribCount; ++i)
            {
                glDisableVertexAttribArray(i);
            }
            m_EnabledVertexAttribCount = index;
        });
    }

    void OpenGLRenderCommandBuffer::BindIndexBuffer(const Ref<IndexBuffer>& indexBuffer)
    {
        Record([this, indexBuffer]()
        {
            m_BoundIndexBuffer = indexBuffer;
            indexBuffer->Bind();
        });
    }

    void OpenGLRenderCommandBuffer::BindShaderResourceSet(uint32_t setIndex, 
                                                          const Ref<ShaderResourceSet>& resourceSet)
    {
        Record([setIndex, resourceSet]()
        {
            auto glSet = std::static_pointer_cast<OpenGLShaderResourceSet>(resourceSet);
            glSet->Bind(setIndex);
        });
    }

    void OpenGLRenderCommandBuffer::BindUniformBuffer(const Ref<UniformBuffer>& uniformBuffer, uint32_t binding) 
    {
        Record([uniformBuffer, binding]()
        {
            uniformBuffer->Bind(binding);
        });
    }

    void OpenGLRenderCommandBuffer::BindUniformBufferRange(const Ref<UniformBuffer>& uniformBuffer,
                                                           uint32_t binding,
                                                           uint32_t offset,
                                                           uint32_t size) 
    {
        Record([uniformBuffer, binding, offset, size]()
        {
            uniformBuffer->BindRange(binding, offset, size);
        });
    }

    void OpenGLRenderCommandBuffer::SetUniformBufferData(const Ref<UniformBuffer>& uniformBuffer,
                                                         const void* data,
                                                         uint32_t size,
                                                         uint32_t offset) 
    {
        FW_CORE_ASSERT(data && size > 0, "Invalid uniform buffer data!");
        FW_CORE_ASSERT(offset + size <= uniformBuffer->GetSize(), "Uniform buffer write out of bounds!");
        
        // Deep-copy into an owning buffer so the caller's stack memory can safely go out of scope.
        // Note: std::shared_ptr or a custom move-only lambda capture is needed if ScopedBuffer is non-copyable.

        Record([uniformBuffer, buf = ScopedBuffer(Buffer::Copy(data, size)), offset]() mutable
        {
            uniformBuffer->SetData(buf.Data(), static_cast<uint32_t>(buf.Size()), offset);
        });
    }


    void OpenGLRenderCommandBuffer::DrawIndexed(uint32_t indexCount, uint32_t firstIndex, int32_t vertexOffset)
    {
        Record([this, indexCount, firstIndex, vertexOffset]()
        {
            uint32_t count = indexCount ? indexCount : m_BoundIndexBuffer->GetCount();
            const void* indexOffset = reinterpret_cast<const void*>(static_cast<uintptr_t>(firstIndex * sizeof(uint32_t)));

            if (vertexOffset == 0)
                glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT, indexOffset);
            else
                glDrawElementsBaseVertex(GL_TRIANGLES, count, GL_UNSIGNED_INT, indexOffset, vertexOffset);
        });
    }

    void OpenGLRenderCommandBuffer::DrawIndexed(const Ref<RenderPipeline>& pipeline,
                                                const Ref<VertexBuffer>& vertexBuffer,
                                                const Ref<IndexBuffer>& indexBuffer,
                                                uint32_t indexCount,
                                                uint32_t baseVertex)
    {
        BindPipeline(pipeline);
        BindVertexBuffer(vertexBuffer);
        BindIndexBuffer(indexBuffer);
        DrawIndexed(indexCount, 0, static_cast<uint32_t>(baseVertex));
    }
}