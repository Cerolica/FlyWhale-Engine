#pragma once

#include "FlyWhale/Core/Core.h"

namespace FlyWhale {

    class UniformBuffer
    {
    public:
        virtual ~UniformBuffer() = default;

        // Uploads raw struct data to the GPU
        virtual void SetData(const void* data, uint32_t size, uint32_t offset = 0) = 0;
        virtual void Bind(uint32_t binding) const = 0;
        virtual void BindRange(uint32_t binding, uint32_t offset, uint32_t size) const = 0;
        virtual void Unbind(uint32_t binding) const = 0;

        virtual uint32_t GetSize() const = 0;
        virtual uint32_t GetRendererID() const = 0;

        static Ref<UniformBuffer> Create(uint32_t size);
    };

}