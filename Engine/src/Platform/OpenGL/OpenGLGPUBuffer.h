#pragma once

#include "FlyWhale/Renderer/GPUBuffer.h"
#include <glad/glad.h>

namespace FlyWhale
{
    class OpenGLGPUBuffer : public GPUBuffer
    {
    public:
        explicit OpenGLGPUBuffer(const GPUBufferSpecification& spec);
        virtual ~OpenGLGPUBuffer() override;

        OpenGLGPUBuffer(const OpenGLGPUBuffer&) = delete;
        OpenGLGPUBuffer& operator=(const OpenGLGPUBuffer&) = delete;

        virtual void SetData(const void* data, uint64_t size, uint64_t offset = 0) override;

        virtual void* Map() override;
        virtual void  Unmap() override;
        virtual void* GetMappedData() const override { return m_MappedData; }

        virtual void FlushMappedRange(uint64_t offset = 0, uint64_t size = WholeBufferSize) override;

        virtual uint64_t           GetSize()        const override { return m_Spec.Size; }
        virtual uint32_t           GetStride()      const override { return m_Spec.Stride; }
        virtual BufferUsage        GetUsage()       const override { return m_Spec.Usage; }
        virtual BufferMemoryUsage  GetMemoryUsage() const override { return m_Spec.MemoryUsage; }
        virtual const std::string& GetDebugName()   const override { return m_Spec.DebugName; }

        virtual void* GetNativeHandle() const override
        {
            return reinterpret_cast<void*>(static_cast<uintptr_t>(m_RendererID));
        }

        GLuint GetRendererID() const { return m_RendererID; }

    private:
        GLbitfield ResolveStorageFlags() const;
        GLbitfield ResolveMapAccessFlags() const;

    private:
        GPUBufferSpecification m_Spec;
        GLuint     m_RendererID       = 0;
        GLbitfield m_StorageFlags     = 0;
        void*      m_MappedData       = nullptr;
        bool       m_IsPersistentlyMapped = false;
    };
}