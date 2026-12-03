#include "fwpch.h"
#include "GPUBuffer.h"

#include "FlyWhale/Renderer/GraphicsDevice.h"

namespace FlyWhale
{

    Ref<GPUBuffer> GPUBuffer::Create(const GPUBufferSpecification& spec)
    {
        return GraphicsDevice::Get().CreateBuffer(spec);
    }

    Ref<GPUBuffer> GPUBuffer::CreateVertex(
        uint64_t sizeInBytes, 
        uint32_t vertexStride, 
        const void* initialData, 
        BufferMemoryUsage memoryUsage,
        const std::string& debugName)
    {
        GPUBufferSpecification spec;
        spec.Size          = sizeInBytes;
        spec.Stride        = vertexStride;
        spec.Usage         = BufferUsage::Vertex | BufferUsage::TransferDst;
        spec.InitialData   = initialData;
        spec.MemoryUsage   = memoryUsage;
        spec.PersistentMap = (memoryUsage == BufferMemoryUsage::CPUToGPU);
        spec.DebugName     = debugName;
        return Create(spec);
    }

    Ref<GPUBuffer> GPUBuffer::CreateIndex(
        uint64_t indexCount, 
        IndexType indexType, 
        const void* initialData,
        BufferMemoryUsage memoryUsage,
        const std::string& debugName)
    {
        const uint32_t stride = GetIndexTypeSize(indexType);

        GPUBufferSpecification spec;
        spec.Size          = indexCount * stride;
        spec.Stride        = stride;
        spec.Usage         = BufferUsage::Index | BufferUsage::TransferDst;
        spec.InitialData   = initialData;
        spec.MemoryUsage   = memoryUsage;
        spec.PersistentMap = (memoryUsage == BufferMemoryUsage::CPUToGPU);
        spec.DebugName     = debugName;
        return Create(spec);
    }

    Ref<GPUBuffer> GPUBuffer::CreateUniform(
        uint64_t sizeInBytes, 
        bool persistentMap,
        const std::string& debugName)
    {
        GPUBufferSpecification spec;
        spec.Size          = sizeInBytes;
        spec.Usage         = BufferUsage::Uniform | BufferUsage::TransferDst;
        spec.MemoryUsage   = BufferMemoryUsage::CPUToGPU;
        spec.PersistentMap = persistentMap;
        spec.DebugName     = debugName;
        return Create(spec);
    }

    Ref<GPUBuffer> GPUBuffer::CreateStorage(
        uint64_t sizeInBytes, 
        uint32_t elementStride, 
        const void* initialData,
        BufferMemoryUsage memoryUsage,
        const std::string& debugName)
    {
        GPUBufferSpecification spec;
        spec.Size          = sizeInBytes;
        spec.Stride        = elementStride;
        spec.Usage         = BufferUsage::Storage | BufferUsage::TransferDst;
        spec.InitialData   = initialData;
        spec.MemoryUsage   = memoryUsage;
        spec.PersistentMap = (memoryUsage == BufferMemoryUsage::CPUToGPU);
        spec.DebugName     = debugName;
        return Create(spec);
    }

    Ref<GPUBuffer> GPUBuffer::CreateStaging(
        uint64_t sizeInBytes,
        const void* initialData,
        const std::string& debugName)
    {
        GPUBufferSpecification spec;
        spec.Size          = sizeInBytes;
        spec.Usage         = BufferUsage::TransferSrc;
        spec.MemoryUsage   = BufferMemoryUsage::CPUToGPU;
        spec.InitialData   = initialData;
        spec.PersistentMap = true;
        spec.DebugName     = debugName;
        return Create(spec);
    }
}