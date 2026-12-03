#include "fwpch.h"
#include "OpenGLGPUBuffer.h"

#include <cstring>
#include "FlyWhale/Renderer/GraphicsDevice.h"

namespace FlyWhale
{

    OpenGLGPUBuffer::OpenGLGPUBuffer(const GPUBufferSpecification& spec)
        : m_Spec(spec)
    {
        FW_PROFILE_FUNCTION();

        FW_CORE_ASSERT(
            m_Spec.Size > 0, 
            "OpenGLGPUBuffer '{0}': Buffer size must be greater than 0!", 
            m_Spec.DebugName
        );
        FW_CORE_ASSERT(
            m_Spec.Usage != BufferUsage::None, 
            "OpenGLGPUBuffer '{0}': BufferUsage cannot be None!", 
            m_Spec.DebugName
        );

        // Enforce persistent mapping automatically for CPUToGPU if requested 
        // or if coherent streaming is expected
        if (m_Spec.MemoryUsage == BufferMemoryUsage::GPUOnly)
        {
            FW_CORE_ASSERT(
                !m_Spec.PersistentMap,
                "OpenGLGPUBuffer '{0}': GPUOnly buffers cannot be persistently mapped!", 
                m_Spec.DebugName);
            m_Spec.PersistentMap = false;
        }

        m_StorageFlags = ResolveStorageFlags();

        glCreateBuffers(1, &m_RendererID);
        glNamedBufferStorage(
            m_RendererID,
            static_cast<GLsizeiptr>(m_Spec.Size),
            m_Spec.InitialData,
            m_StorageFlags
        );

        if (!m_Spec.DebugName.empty() && glObjectLabel != nullptr)
        {
            glObjectLabel(
                GL_BUFFER,
                m_RendererID,
                static_cast<GLsizei>(m_Spec.DebugName.size()),
                m_Spec.DebugName.c_str()
            );
        }

        if (m_Spec.PersistentMap &&
            (m_Spec.MemoryUsage == BufferMemoryUsage::CPUToGPU || 
             m_Spec.MemoryUsage == BufferMemoryUsage::GPUToCPU))
        {
            m_MappedData = glMapNamedBufferRange(
                m_RendererID,
                0,
                static_cast<GLsizeiptr>(m_Spec.Size),
                ResolveMapAccessFlags()
            );

            FW_CORE_ASSERT(
                m_MappedData != nullptr,
                "OpenGLGPUBuffer '{0}': Failed to persistently map buffer!", 
                m_Spec.DebugName
            );
            m_IsPersistentlyMapped = (m_MappedData != nullptr);
        }
    }

    OpenGLGPUBuffer::~OpenGLGPUBuffer()
    {
        FW_PROFILE_FUNCTION();

        if (m_RendererID == 0)
            return;
        
        const GLuint bufferID = m_RendererID;
        const bool wasMapped = (m_MappedData != nullptr);

        m_RendererID = 0;
        m_MappedData = nullptr;
        m_IsPersistentlyMapped = false;

        // Defer deletion until all in-flight frames referencing this buffer have completed
        if (GraphicsDevice::IsInitialized())
        {
            GraphicsDevice::Get().SubmitResourceFree([bufferID, wasMapped]()
            {
                if (wasMapped)
                    glUnmapNamedBuffer(bufferID);
                glDeleteBuffers(1, &bufferID);
            });
        }
        else
        {
            if (wasMapped)
                glUnmapNamedBuffer(bufferID);
            glDeleteBuffers(1, &bufferID);
        }
    }

    GLbitfield OpenGLGPUBuffer::ResolveStorageFlags() const
    {
        switch (m_Spec.MemoryUsage)
        {
            case BufferMemoryUsage::GPUOnly:
            {
                // Allow glNamedBufferSubData if TransferDst is set; otherwise
                // purely immutable VRAM
                return HasFlag(m_Spec.Usage, BufferUsage::TransferDst)
                    ? GL_DYNAMIC_STORAGE_BIT
                    : 0;
            }

            case BufferMemoryUsage::CPUToGPU:
            {
                GLbitfield flags = GL_MAP_WRITE_BIT | GL_DYNAMIC_STORAGE_BIT;
                if (m_Spec.PersistentMap)
                    flags |= GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT;
                return flags;
            }

            case BufferMemoryUsage::GPUToCPU:
            {
                // GL_CLIENT_STORAGE_BIT hints the driver to place the buffer 
                // in host-cached RAM for fast CPU reads
                GLbitfield flags = GL_MAP_READ_BIT | GL_CLIENT_STORAGE_BIT;
                if (m_Spec.PersistentMap)
                    flags |= GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT;
                return flags;
            }
        }

        return 0;
    }

    GLbitfield OpenGLGPUBuffer::ResolveMapAccessFlags() const
    {
        if (m_Spec.MemoryUsage == BufferMemoryUsage::CPUToGPU)
        {
            GLbitfield flags = GL_MAP_WRITE_BIT;
            if (m_Spec.PersistentMap)
                flags |= GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT;
            return flags;
        }

        if (m_Spec.MemoryUsage == BufferMemoryUsage::GPUToCPU)
        {
            GLbitfield flags = GL_MAP_READ_BIT;
            if (m_Spec.PersistentMap)
                flags |= GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT;
            return flags;
        }

        return 0;
    }

    void OpenGLGPUBuffer::SetData(
        const void* data, 
        uint64_t size, 
        uint64_t offset)
    {
        FW_PROFILE_FUNCTION();

        if (!data || size == 0)
            return;

        FW_CORE_ASSERT(
            offset + size <= m_Spec.Size,
            "OpenGLGPUBuffer '{0}': SetData out of bounds "
            "(offset={1}, size={2}, capacity={3})!",
            m_Spec.DebugName, offset, size, m_Spec.Size
        );
        if (offset + size > m_Spec.Size)
            return;

        // Fast path: write directly into persistently mapped coherent memory 
        // (zero driver call overhead)
        if (m_MappedData != nullptr)
        {
            std::memcpy(
                static_cast<uint8_t*>(m_MappedData) + offset, 
                data,
                static_cast<size_t>(size) 
            );
            return;
        }

        // Standard DSA upload path (requires GL_DYNAMIC_STORAGE_BIT)
        FW_CORE_ASSERT(
            (m_StorageFlags & GL_DYNAMIC_STORAGE_BIT) != 0,
            "OpenGLGPUBuffer '{0}': SetData called on immutable buffer without " 
            "BufferUsage::TransferDst!",
            m_Spec.DebugName
        );

        glNamedBufferSubData(
            m_RendererID,
            static_cast<GLintptr>(offset),
            static_cast<GLsizeiptr>(size),
            data
        );
    }

    void* OpenGLGPUBuffer::Map()
    {
        FW_PROFILE_FUNCTION();

        if (m_MappedData != nullptr)
            return m_MappedData;
        
        FW_CORE_ASSERT(
            m_Spec.MemoryUsage != BufferMemoryUsage::GPUOnly,
            "OpenGLGPUBuffer '{0}': Cannot Map() a GPUOnly buffer!", 
            m_Spec.DebugName
        );
        if (m_Spec.MemoryUsage == BufferMemoryUsage::GPUOnly)
            return nullptr;
        
        m_MappedData = glMapNamedBufferRange(
            m_RendererID,
            0, // Maybe should add offset here
            static_cast<GLsizeiptr>(m_Spec.Size),
            ResolveMapAccessFlags()
        );

        FW_CORE_ASSERT(
            m_MappedData != nullptr,
            "OpenGLGPUBuffer '{0}': glMapNamedBufferRange failed!", 
            m_Spec.DebugName
        );
        return m_MappedData;
    }

    void OpenGLGPUBuffer::Unmap()
    {
        FW_PROFILE_FUNCTION();

        // Persistently mapped buffers stay mapped until destruction
        if (m_IsPersistentlyMapped || m_MappedData == nullptr)
            return;

        glUnmapNamedBuffer(m_RendererID);
        m_MappedData = nullptr;
    }

    void OpenGLGPUBuffer::FlushMappedRange(uint64_t offset, uint64_t size)
    {
        // Buffers mapped with GL_MAP_COHERENT_BIT are automatically 
        // coherent with the GPU
        if ((m_StorageFlags & GL_MAP_COHERENT_BIT) != 0 || 
            m_MappedData == nullptr)
            return;
        
        const uint64_t flushSize = (size == WholeBufferSize) 
            ? (m_Spec.Size - offset) : size;
        
        glFlushMappedNamedBufferRange(
            m_RendererID,
            static_cast<GLintptr>(offset),
            static_cast<GLsizeiptr>(flushSize)
        );
    }

}