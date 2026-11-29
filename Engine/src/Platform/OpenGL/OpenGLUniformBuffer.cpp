#include "fwpch.h"
#include "OpenGLUniformBuffer.h"

#include <glad/glad.h>

namespace FlyWhale
{
    // Using OpenGL 4.5+ Direct State Access (DSA) keeps the implementation clean and avoids disturbing global OpenGL state
    // Idk how to do it in older version anyway
    OpenGLUniformBuffer::OpenGLUniformBuffer(uint32_t size)
        : m_Size(size)
    {
        glCreateBuffers(1, &m_RendererID);
        glNamedBufferData(m_RendererID, size, nullptr, GL_DYNAMIC_DRAW);

    }

    OpenGLUniformBuffer::~OpenGLUniformBuffer()
    {
        glDeleteBuffers(1, &m_RendererID);
    }

    void OpenGLUniformBuffer::SetData(const void* data, uint32_t size, uint32_t offset)
    {
        glNamedBufferSubData(m_RendererID, offset, size, data);
    }

    void OpenGLUniformBuffer::Bind(uint32_t binding) const
    {
        glBindBufferBase(GL_UNIFORM_BUFFER, binding, m_RendererID);
    }

    void OpenGLUniformBuffer::BindRange(uint32_t binding, uint32_t offset, uint32_t size) const
    {
        glBindBufferRange(GL_UNIFORM_BUFFER, binding, m_RendererID, offset, size);
    }

    void OpenGLUniformBuffer::Unbind(uint32_t binding) const
    {
        glBindBufferBase(GL_UNIFORM_BUFFER, binding, 0);
        
    }

}