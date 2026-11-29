#pragma once

#include "FlyWhale/Renderer/RenderPass.h"

namespace FlyWhale
{
    class OpenGLRenderPass : public RenderPass
    {
    public:
        OpenGLRenderPass(const RenderPassSpecification& spec)
            : m_Specification(spec) {}

        virtual ~OpenGLRenderPass() = default;

        virtual RenderPassSpecification& GetSpecification() override { return m_Specification; }
        virtual const RenderPassSpecification& GetSpecification() const override { return m_Specification; }

    private:
        RenderPassSpecification m_Specification;
    };
}