#pragma once

#include "FlyWhale/Renderer/RenderPipeline.h"
#include <glad/glad.h>

namespace FlyWhale
{    

    class OpenGLRenderPipeline : public RenderPipeline
    {
    public:
        OpenGLRenderPipeline(const RenderPipelineSpecification& spec);
        virtual ~OpenGLRenderPipeline();

        virtual const RenderPipelineSpecification& GetSpecification() const override { return m_Specification;}
        virtual void Bind() override;

    private:
        RenderPipelineSpecification m_Specification;
        uint32_t m_RendererID; // This is the OpenGL VAO ID!
    };
}