#pragma once

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "FlyWhale/Renderer/GraphicsDevice.h"
#include "FlyWhale/Renderer/GPUBuffer.h"
#include "FlyWhale/Core/Log.h"

namespace FlyWhale
{
    // Per-frame-in-flight linear bump allocator over a persistently mapped GPUBuffer.
    // Ideal for Set 0 (Global Camera), Set 3 (Per-Object Transforms), and dynamic batch vertices.
    class DynamicBufferAllocator
    {
    public:
        void Init(
            uint64_t bytesPerFrame, 
            BufferUsage usage = BufferUsage::Uniform,
            const std::string& debugName = "DynamicRingBuffer")
        {
            auto& device = GraphicsDevice::Get();
            const uint32_t framesInFlight = std::max(device.GetFramesInFlight(), 1u);

            if (HasFlag(usage, BufferUsage::Uniform))
                m_DefaultAlignment = device.GetCapabilities().MinUniformBufferOffsetAlignment;
            else if (HasFlag(usage, BufferUsage::Storage))
                m_DefaultAlignment = device.GetCapabilities().MinStorageBufferOffsetAlignment;
            else
                m_DefaultAlignment = 16;

            m_FrameBuffers.resize(framesInFlight);
            for (uint32_t i = 0; i < framesInFlight; ++i)
            {
                GPUBufferSpecification spec;
                spec.Size          = bytesPerFrame;
                spec.Stride        = 0;
                spec.Usage         = usage;
                spec.MemoryUsage   = BufferMemoryUsage::CPUToGPU;
                spec.PersistentMap = true;
                spec.DebugName     = debugName + "_Frame" + std::to_string(i);
                m_FrameBuffers[i]  = device.CreateBuffer(spec);
            }
        }

        void Shutdown()
        {
            m_FrameBuffers.clear();
            m_CurrentOffset = 0;
            m_CurrentFrame  = 0;
        }

        void BeginFrame(uint32_t frameIndex)
        {
            if (m_FrameBuffers.empty())
                return;

            m_CurrentFrame  = frameIndex % static_cast<uint32_t>(m_FrameBuffers.size());
            m_CurrentOffset = 0;
        }

        BufferAllocation Allocate(uint64_t size, uint64_t alignment = 0)
        {
            if (m_FrameBuffers.empty() || size == 0)
                return {};

            const uint64_t effectiveAlignment = std::max(alignment, m_DefaultAlignment);
            const uint64_t alignedOffset      = AlignUp(m_CurrentOffset, effectiveAlignment);
            auto& buffer = m_FrameBuffers[m_CurrentFrame];

            if (!buffer || alignedOffset + size > buffer->GetSize())
            {
                FW_CORE_ERROR("DynamicBufferAllocator '{0}': Out of ring memory! Requested {1} bytes at offset {2} (capacity {3}).",
                    buffer ? buffer->GetDebugName() : "Invalid", size, alignedOffset, buffer ? buffer->GetSize() : 0);
                FW_CORE_ASSERT(false, "DynamicBufferAllocator out of memory for current frame!");
                return {};
            }

            m_CurrentOffset = alignedOffset + size;

            BufferAllocation allocation;
            allocation.Buffer     = buffer;
            allocation.Offset     = alignedOffset;
            allocation.Size       = size;
            allocation.MappedData = static_cast<uint8_t*>(buffer->GetMappedData()) + alignedOffset;
            return allocation;
        }

        uint64_t GetAllocatedBytesThisFrame() const { return m_CurrentOffset; }

    private:
        static constexpr uint64_t AlignUp(uint64_t value, uint64_t alignment)
        {
            return (alignment > 0) ? ((value + alignment - 1) & ~(alignment - 1)) : value;
        }

    private:
        std::vector<Ref<GPUBuffer>> m_FrameBuffers;
        uint64_t m_DefaultAlignment = 256;
        uint64_t m_CurrentOffset    = 0;
        uint32_t m_CurrentFrame     = 0;
    };
}