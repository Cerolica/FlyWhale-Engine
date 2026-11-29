#pragma once

#include "FlyWhale/Renderer/Shader.h"
#include "FlyWhale/Renderer/RenderPass.h"
#include "FlyWhale/Renderer/RenderPipeline.h"
#include "FlyWhale/Renderer/Material.h"
#include "FlyWhale/Renderer/Buffer.h"
#include "FlyWhale/Renderer/UniformBuffer.h"
#include "FlyWhale/Renderer/ShaderResourceSet.h"

namespace FlyWhale
{

    class RenderCommandBuffer
    {
    public:
        virtual ~RenderCommandBuffer() = default;

        // Lifecycle
        virtual void Begin() = 0;
        virtual void End() = 0;
        virtual void Submit() = 0;

        // Render Pass scope
        virtual void BeginRenderPass(const Ref<RenderPass>& renderPass) = 0;
        virtual void EndRenderPass() = 0;

        // Dynamic viewport / scissor
        virtual void SetViewport(uint32_t x, uint32_t y, uint32_t width, uint32_t height) = 0;
        virtual void SetScissor(uint32_t x, uint32_t y, uint32_t width, uint32_t height) = 0;
        virtual void DisableScissor() = 0;

        // Binding
        virtual void BindPipeline(const Ref<RenderPipeline>& pipeline) = 0;
        virtual void BindMaterial(const Ref<Material>& material) = 0;
        virtual void BindVertexBuffer(const Ref<VertexBuffer>& vertexBuffer) = 0;
        virtual void BindIndexBuffer(const Ref<IndexBuffer>& indexBuffer) = 0;
        virtual void BindShaderResourceSet(uint32_t setIndex, 
                                           const Ref<ShaderResourceSet>& resourceSet) = 0;

        // Binding and other stuff for uniform buffer
        virtual void BindUniformBuffer(const Ref<UniformBuffer>& uniformBuffer, uint32_t binding) = 0;
        virtual void BindUniformBufferRange(const Ref<UniformBuffer>& uniformBuffer,
                                            uint32_t binding,
                                            uint32_t offset,
                                            uint32_t size) = 0;
        virtual void SetUniformBufferData(const Ref<UniformBuffer>& uniformBuffer,
                                          const void* data,
                                          uint32_t size,
                                          uint32_t offset = 0) = 0;

        // Draw commands
        // Low-level draw (assumes pipeline, material, VB, IB are already bound)
        virtual void DrawIndexed(uint32_t indexCount, uint32_t firstIndex = 0, int32_t vertexOffset = 0) = 0;

        // Convenience draw (binds pipeline + buffers and issues draw)
        virtual void DrawIndexed(const Ref<RenderPipeline>& pipeline,
                                 const Ref<VertexBuffer>& vertexBuffer,
                                 const Ref<IndexBuffer>& indexBuffer,
                                 uint32_t indexCount = 0,
                                 uint32_t baseVertex = 0) = 0;

        //static Ref<RenderCommandBuffer> Create(uint32_t count = 0, const std::string& debugName = "");
        static Ref<RenderCommandBuffer> Create(size_t pageSize = 1024 * 1024);
    };
}