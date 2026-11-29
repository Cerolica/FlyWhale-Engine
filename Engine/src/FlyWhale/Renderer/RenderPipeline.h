#pragma once

#include "FlyWhale/Core/Core.h"
#include "FlyWhale/Renderer/Shader.h"
#include "FlyWhale/Renderer/Buffer.h"
#include "FlyWhale/Renderer/RenderPass.h"

namespace FlyWhale
{

    struct MeshGeometry
    {
        Ref<VertexBuffer> VBO;
        Ref<IndexBuffer> IBO;
    };

    struct RenderPipelineSpecification
    {
        Ref<Shader> Shader;
        BufferLayout Layout;
        Ref<RenderPass> RenderPass; // OpenGL doesn't use this but Vulkan do
        std::string DebugName;
    };

    class RenderPipeline
    {
    public:
        virtual ~RenderPipeline() = default;

        virtual const RenderPipelineSpecification& GetSpecification() const = 0;
        virtual void Bind() = 0;

        static Ref<RenderPipeline> Create(const RenderPipelineSpecification& spec);
    };
}