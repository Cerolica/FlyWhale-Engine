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

        OpenGLRenderPipeline(const OpenGLRenderPipeline&) = delete;
        OpenGLRenderPipeline& operator=(const OpenGLRenderPipeline&) = delete;
        
        virtual const RenderPipelineSpecification& GetSpecification() const override { return m_Specification;}
        virtual void Bind() override;

        // Applies shader, VAO, rasterizer, depth-stencil, and blend states with delta filtering
        void ApplyFixedFunctionState() const;

        GLuint   GetVertexArrayID() const { return m_VertexArrayID; }
        GLenum   GetGLTopology()    const { return m_GLTopology; }
        uint32_t GetBindingStride(uint32_t bindingSlot) const;

    private:
        void BuildVertexArrayObject();
    
    private:
        RenderPipelineSpecification m_Specification;
        GLuint m_VertexArrayID = 0;
        GLenum m_GLTopology    = GL_TRIANGLES;

        // Fast O(1) lookup of vertex stride per binding slot when BindVertexBuffer(slot, ...) is called
        std::unordered_map<uint32_t, uint32_t> m_BindingStrides;
    };
}