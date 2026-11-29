#pragma once

#include "FlyWhale/Renderer/UniformBuffer.h"

namespace FlyWhale
{

    class OpenGLUniformBuffer : public UniformBuffer
    {
    public:
        OpenGLUniformBuffer(uint32_t size);
        virtual ~OpenGLUniformBuffer();

        virtual void SetData(const void* data, uint32_t size, uint32_t offset = 0) override;
        virtual void Bind(uint32_t binding) const override;
        virtual void BindRange(uint32_t binding, uint32_t offset, uint32_t size) const override;
        virtual void Unbind(uint32_t binding) const override;

        virtual uint32_t GetSize() const override { return m_Size; }
        virtual uint32_t GetRendererID() const override { return m_RendererID; }
    private:
        uint32_t m_RendererID = 0;
        uint32_t m_Size = 0;
    };
}