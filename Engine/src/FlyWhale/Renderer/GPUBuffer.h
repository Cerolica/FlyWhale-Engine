#pragma once

#include <cstdint>
#include <string>
#include <type_traits>

#include "FlyWhale/Core/Core.h"

namespace FlyWhale
{

    inline constexpr uint64_t WholeBufferSize 
        = (std::numeric_limits<uint64_t>::max)();

    // Bitmask defining how the GPU pipeline may bind and access a buffer.
    // Combining flags (e.g., Storage | Vertex | Indirect) enables zero-copy 
    // GPU-driven pipelines.
    enum class BufferUsage : uint32_t
    {
        None        = 0,
        Vertex      = 1 << 0, // Vertex input stream (VBO)
        Index       = 1 << 1, // Index buffer (IBO / EBO)
        Uniform     = 1 << 2, // Constant / Uniform buffer (UBO, std140)
        Storage     = 1 << 3, // Read/write structured buffer (SSBO / UAV, std430)
        Indirect    = 1 << 4, // Arguments for DrawIndexedIndirect / DispatchIndirect
        TransferSrc = 1 << 5, // Source for GPU copy / staging upload
        TransferDst = 1 << 6  // Destination for GPU copy / staging upload
    };

    inline constexpr BufferUsage operator|(BufferUsage a, BufferUsage b)
    {
        return static_cast<BufferUsage>(
            static_cast<std::underlying_type_t<BufferUsage>>(a) |
            static_cast<std::underlying_type_t<BufferUsage>>(b)
        );
    }

    inline constexpr BufferUsage operator&(BufferUsage a, BufferUsage b)
    {
        return static_cast<BufferUsage>(
            static_cast<std::underlying_type_t<BufferUsage>>(a) &
            static_cast<std::underlying_type_t<BufferUsage>>(b)
        );
    }

    inline constexpr BufferUsage& operator|=(BufferUsage& a, BufferUsage b)
    {
        a = a | b;
        return a;
    }

    inline constexpr bool HasFlag(BufferUsage value, BufferUsage flag)
    {
        return (value & flag) == flag;
    }

    // Expresses CPU/GPU memory placement and access frequency without leaking API heap flags.
    enum class BufferMemoryUsage : uint8_t
    {
        GPUOnly = 0, // Device-local VRAM. Fastest GPU reads; updated via SetData() / staging copy.
        CPUToGPU,    // Persistently mapped host-visible memory. Best for per-frame UBOs & dynamic batches.
        GPUToCPU     // Host-readable cached memory. Best for GPU readbacks (picking, screenshots, stats).
    };

    enum class IndexType : uint8_t
    {
        UInt16 = 0,
        UInt32,
        UInt64
    };

    constexpr uint32_t GetIndexTypeSize(IndexType type)
    {
        switch (type)
        {
            case IndexType::UInt16: return sizeof(uint16_t);
            case IndexType::UInt32: return sizeof(uint32_t);
            case IndexType::UInt64: return sizeof(uint64_t);
            default: return sizeof(uint32_t);
        }
    }

    struct GPUBufferSpecification
    {
        uint64_t          Size          = 0;                          // Total allocation size in bytes
        uint32_t          Stride        = 0;                          // Element stride in bytes (4 for uint32 indices, vertex size, etc.)
        BufferUsage       Usage         = BufferUsage::None;          // Bitmask of allowed pipeline usages
        BufferMemoryUsage MemoryUsage   = BufferMemoryUsage::GPUOnly; // Memory placement intent
        const void*       InitialData   = nullptr;                    // Optional initial payload (copied synchronously on creation)
        bool              PersistentMap = false;  // Keep mapped for lifetime (valid for CPUToGPU / GPUToCPU)
        std::string       DebugName;                                // Label shown in RenderDoc / PIX / Xcode GPU Debugger
    };

    // Lightweight slice returned by GraphicsDevice's per-frame dynamic ring allocator.
    struct BufferAllocation
    {
        Ref<class GPUBuffer> Buffer;               // Backing ring buffer for the current frame-in-flight
        uint64_t             Offset     = 0;       // Aligned byte offset within Buffer
        uint64_t             Size       = 0;       // Requested allocation size in bytes
        void*                MappedData = nullptr; // CPU pointer ready for immediate memcpy

        bool IsValid() const { return Buffer != nullptr && MappedData != nullptr; }

        template<typename T>
        T* As() const { return reinterpret_cast<T*>(MappedData); }
    };

    class GPUBuffer
    {
    public:
        virtual ~GPUBuffer() = default;

        // Uploads CPU data into [offset, offset + size).
        // - For CPUToGPU buffers: copies directly into persistently mapped memory.
        // - For GPUOnly buffers: issues an immediate upload (glNamedBufferSubData or staging transfer).
        virtual void SetData(const void* data, uint64_t size, uint64_t offset = 0) = 0;

        // Maps the buffer into CPU address space.
        // For CPUToGPU buffers, this is an O(1) no-op returning the persistent pointer.
        virtual void* Map() = 0;
        virtual void Unmap() = 0;
        virtual void* GetMappedData() const = 0;

        // Explicitly flushes CPU writes to GPU on non-coherent memory (no-op on coherent heaps).
        virtual void FlushMappedRange(uint64_t offset = 0, uint64_t size = UINT64_MAX) = 0;

        // Metadata getters
        virtual uint64_t           GetSize()        const = 0;
        virtual uint32_t           GetStride()      const = 0;
        virtual BufferUsage        GetUsage()       const = 0;
        virtual BufferMemoryUsage  GetMemoryUsage() const = 0;
        virtual const std::string& GetDebugName()   const = 0;

        // Escape hatch for interop (ImGui backends, native plugins, debuggers):
        // OpenGL: (void*)(uintptr_t)GLuint | 
        // Vulkan: VkBuffer | 
        // DX12: ID3D12Resource*
        virtual void* GetNativeHandle() const = 0;

        // Ergonomic factory helpers (all delegate to 
        // GraphicsDevice::Get().CreateBuffer)
        static Ref<GPUBuffer> Create(const GPUBufferSpecification& spec);

        static Ref<GPUBuffer> CreateVertex(
            uint64_t sizeInBytes, 
            uint32_t vertexStride, 
            const void* initialData = nullptr, 
            BufferMemoryUsage memoryUsage = BufferMemoryUsage::GPUOnly,
            const std::string& debugName = "VertexBuffer"
        );

        static Ref<GPUBuffer> CreateIndex(
            uint64_t indexCount, 
            IndexType indexType = IndexType::UInt32, 
            const void* initialData = nullptr,
            BufferMemoryUsage memoryUsage = BufferMemoryUsage::GPUOnly,
            const std::string& debugName = "IndexBuffer"
        );

        static Ref<GPUBuffer> CreateUniform(
            uint64_t sizeInBytes, 
            bool persistentMap = true,
            const std::string& debugName = "UniformBuffer"
        );

        static Ref<GPUBuffer> CreateStorage(
            uint64_t sizeInBytes, 
            uint32_t elementStride = 0, 
            const void* initialData = nullptr,
            BufferMemoryUsage memoryUsage = BufferMemoryUsage::GPUOnly,
            const std::string& debugName = "StorageBuffer"
        );

        static Ref<GPUBuffer> CreateStaging(
            uint64_t sizeInBytes,
            const void* initialData = nullptr,
            const std::string& debugName = "StagingBuffer"
        );
    };

    // TODO: remove old UniformBuffer and replace with this line
    // Zero-rewrite compatibility alias for existing Material & ShaderResourceSet code
    //using UniformBuffer = GPUBuffer;
}