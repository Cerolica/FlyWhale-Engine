#pragma once

#include "FlyWhale/Core/Log.h"
#include "UniformBuffer.h"
#include <unordered_map>

namespace FlyWhale
{

    class UniformBufferSet
    {
    public:
        UniformBufferSet(uint32_t framesInFlight) 
            : m_FramesInFlight(framesInFlight) {}

        void Create(uint32_t size, uint32_t binding)
        {
            for (uint32_t frame = 0; frame < m_FramesInFlight; frame++)
            {
                m_UniformBuffers[frame][binding] = UniformBuffer::Create(size);
            }
        }

        Ref<UniformBuffer> Get(uint32_t binding, uint32_t frame = 0)
        {
            FW_CORE_ASSERT(m_UniformBuffers.find(frame) != m_UniformBuffers.end(), "Frame not found!");
            FW_CORE_ASSERT(m_UniformBuffers.at(frame).find(binding) != m_UniformBuffers.at(frame).end(), "Binding not found!");
            return m_UniformBuffers.at(frame).at(binding);
        }

        void Set(Ref<UniformBuffer> uniformBuffer, uint32_t binding, uint32_t frame = 0)
        {
            m_UniformBuffers[frame][binding] = uniformBuffer;
        }
        
    private:
        uint32_t m_FramesInFlight;

        // frame->binding->uniformbuffer
        std::unordered_map<uint32_t, std::unordered_map<uint32_t, Ref<UniformBuffer>>> m_UniformBuffers;
    };
}