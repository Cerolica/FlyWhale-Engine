#include "fwpch.h"
#include "OpenGLRenderPipeline.h"

namespace FlyWhale
{

    OpenGLRenderPipeline::OpenGLRenderPipeline(const RenderPipelineSpecification& spec)
        : m_Specification(spec)
    {
        glGenVertexArrays(1, &m_RendererID);
        glBindVertexArray(m_RendererID);
    }

    OpenGLRenderPipeline::~OpenGLRenderPipeline()
    {
        glDeleteVertexArrays(1, &m_RendererID);
    }

    void OpenGLRenderPipeline::Bind()
    {
        m_Specification.Shader->Bind();
        glBindVertexArray(m_RendererID);
    }

}