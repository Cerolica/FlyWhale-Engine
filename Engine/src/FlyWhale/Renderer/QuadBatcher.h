#pragma once

#include "FlyWhale/Renderer/Buffer.h"
#include "FlyWhale/Renderer/Shader.h"
#include "FlyWhale/Renderer/Material.h"
#include "FlyWhale/Renderer/RenderPipeline.h"
#include "FlyWhale/Renderer/UniformBuffer.h"
#include "FlyWhale/Renderer/ShaderResourceSet.h"
#include "FlyWhale/Renderer/RenderCommandBuffer.h"
#include "FlyWhale/Renderer/Texture.h"
#include "FlyWhale/Renderer/Renderer.h"

#include <vector>
#include <array>
#include <unordered_map>
#include <string>

namespace FlyWhale
{

    struct BatchStatistics
    {
        uint32_t DrawCalls = 0;
        uint32_t QuadCount = 0;

        uint32_t GetTotalVertexCount() const { return QuadCount * 4; }
        uint32_t GetTotalIndexCount()  const { return QuadCount * 6; }
    };

    struct QuadBatcherConfig
    {
        std::string DebugName = "QuadBatcher";
        uint32_t MaxQuadsPerBatch = 20000;
        uint32_t MaxQuadsPerFrame = 100000; // Total append capacity across all BeginScene calls in 1 frame
        uint32_t MaxTextureSlots  = 32;
        Ref<Shader> DefaultShader;
        BufferLayout VertexLayout;
        Ref<RenderPass> TargetRenderPass;   // Defaults to SwapChainRenderPass if null
    };

    template<typename VertexT>
    class QuadBatcher
    {
    public:
        void Init(const QuadBatcherConfig& config)
        {
            m_Config = config;
            m_MaxVerticesPerBatch = config.MaxQuadsPerBatch * 4;
            m_MaxIndicesPerBatch  = config.MaxQuadsPerBatch * 6;
            m_MaxVerticesPerFrame = config.MaxQuadsPerFrame * 4;

            // Static Index Buffer
            std::vector<uint32_t> quadIndices(m_MaxIndicesPerBatch);
            uint32_t offset = 0;
            for (uint32_t i = 0; i < m_MaxIndicesPerBatch; i += 6)
            {
                quadIndices[i + 0] = offset + 0;
                quadIndices[i + 1] = offset + 1;
                quadIndices[i + 2] = offset + 2;
                quadIndices[i + 3] = offset + 2;
                quadIndices[i + 4] = offset + 3;
                quadIndices[i + 5] = offset + 0;
                offset += 4;
            }
            m_QuadIndexBuffer = IndexBuffer::Create(quadIndices.data(), m_MaxIndicesPerBatch);

            // White Texture (Slot 0)
            m_WhiteTexture = Texture2D::Create(1, 1);
            uint32_t whiteData = 0xffffffff;
            m_WhiteTexture->SetData(&whiteData, sizeof(uint32_t));
            m_TextureSlots.resize(config.MaxTextureSlots, nullptr);
            m_TextureSlots[0] = m_WhiteTexture;

            // Default Pipeline
            m_DefaultPipeline = GetOrCreatePipeline(config.DefaultShader);

            // Global Resource Set Layout (Set 0 = Camera/Projection UBO)
            ShaderResourceSetLayoutSpecification globalLayoutSpec;
            globalLayoutSpec.SetIndex = 0;
            globalLayoutSpec.Bindings = {
                { 0, ShaderResourceType::UniformBuffer, ShaderStage::Vertex, 1 }
            };
            m_GlobalResourceSetLayout = ShaderResourceSetLayout::Create(globalLayoutSpec);

            // Per-Frame-in-Flight Resources
            uint32_t framesInFlight = Renderer::GetFramesInFlight();
            FW_CORE_ASSERT(framesInFlight > 0, "QuadBatcher requires FramesInFlight > 0!");
            m_Frames.resize(framesInFlight);

            for (uint32_t i = 0; i < framesInFlight; ++i)
            {
                auto& frame = m_Frames[i];
                frame.QuadVertexBuffer = VertexBuffer::Create(m_MaxVerticesPerFrame * sizeof(VertexT));
                frame.CameraUniformBuffer = UniformBuffer::Create(sizeof(Matrix4));
                frame.GlobalResourceSet = ShaderResourceSet::Create(m_GlobalResourceSetLayout);
                frame.GlobalResourceSet->SetUniformBuffer(0, frame.CameraUniformBuffer);
                frame.GlobalResourceSet->Bake();

                AcquireBatchMaterial(frame);
                frame.BatchMaterialIndex = 0;
            }

            // CPU Staging Buffer (sized for one batch)
            m_VertexBufferBase = new VertexT[m_MaxVerticesPerBatch];
            m_VertexBufferPtr  = m_VertexBufferBase;
        }

        void Shutdown()
        {
            delete[] m_VertexBufferBase;
            m_VertexBufferBase = nullptr;
            m_VertexBufferPtr  = nullptr;

            m_Frames.clear();
            m_PipelineCache.clear();
            m_TextureSlots.clear();
            m_QuadIndexBuffer.reset();
            m_DefaultPipeline.reset();
            m_WhiteTexture.reset();
            m_GlobalResourceSetLayout.reset();
            m_ActiveMaterial.reset();
            m_ActiveCommandBuffer.reset();
        }

        // Called ONCE per frame by Renderer::BeginFrame()
        void BeginFrame(uint32_t frameIndex)
        {
            m_ActiveFrameIndex = frameIndex;
            auto& frame = m_Frames[m_ActiveFrameIndex];
            frame.QuadVertexOffset   = 0;
            frame.BatchMaterialIndex = 0;
            ResetStats();
        }

        // Safe to call MULTIPLE times per frame (different layers, viewports, FBOs)
        void BeginScene(const Ref<RenderCommandBuffer>& commandBuffer, const Matrix4& viewProjection)
        {
            m_ActiveCommandBuffer = commandBuffer;
            auto& frame = m_Frames[m_ActiveFrameIndex];

            // Recorded into command buffer, so multiple BeginScene calls won't clobber each other's UBO!
            m_ActiveCommandBuffer->SetUniformBufferData(
                frame.CameraUniformBuffer, &viewProjection, sizeof(Matrix4));

            m_UsingDefaultMaterial = true;
            m_ActiveMaterial = AcquireBatchMaterial(frame);

            StartBatch();
        }

        void EndScene()
        {
            Flush();
            m_ActiveCommandBuffer = nullptr;
        }

        // Switch to a custom material (flushes current batch if needed)
        void SetMaterial(const Ref<Material>& material)
        {
            if (m_UsingDefaultMaterial || m_ActiveMaterial != material)
            {
                Flush();
                m_UsingDefaultMaterial = false;
                m_ActiveMaterial = material;
                StartBatch();
            }
        }

        void EnsureDefaultMaterial()
        {
            if (!m_UsingDefaultMaterial)
            {
                Flush();
                m_UsingDefaultMaterial = true;
                m_ActiveMaterial = AcquireBatchMaterial(m_Frames[m_ActiveFrameIndex]);
                StartBatch();
            }
        }

        // Safely finds or binds a texture slot (auto-flushes if full)
        float FindOrAddTextureSlot(const Ref<Texture2D>& texture)
        {
            if (!texture)
                return 0.0f;

            for (uint32_t i = 1; i < m_TextureSlotIndex; ++i)
            {
                if (*m_TextureSlots[i] == *texture)
                    return static_cast<float>(i);
            }

            if (m_TextureSlotIndex >= m_Config.MaxTextureSlots)
                NextBatch();

            float textureIndex = static_cast<float>(m_TextureSlotIndex);
            m_TextureSlots[m_TextureSlotIndex] = texture;
            m_ActiveMaterial->Set("u_Textures", texture, m_TextureSlotIndex);
            m_TextureSlotIndex++;
            return textureIndex;
        }

        // Reserves 4 contiguous vertices in the CPU staging buffer, flushing if full
        VertexT* AllocateQuadVertices()
        {
            if (m_QuadIndexCount >= m_MaxIndicesPerBatch)
                NextBatch();

            VertexT* ptr = m_VertexBufferPtr;
            m_VertexBufferPtr += 4;
            m_QuadIndexCount  += 6;
            m_Stats.QuadCount++;
            return ptr;
        }

        void Flush()
        {
            if (m_QuadIndexCount == 0)
                return;

            FW_CORE_ASSERT(m_ActiveCommandBuffer, "QuadBatcher::Flush called without an active RenderCommandBuffer!");

            auto& frame = m_Frames[m_ActiveFrameIndex];
            uint32_t vertexCount = static_cast<uint32_t>(m_VertexBufferPtr - m_VertexBufferBase);

            FW_CORE_ASSERT(frame.QuadVertexOffset + vertexCount <= m_MaxVerticesPerFrame,
                "QuadBatcher frame vertex buffer overflow! Increase MaxQuadsPerFrame.");

            uint32_t dataSize   = vertexCount * sizeof(VertexT);
            uint32_t byteOffset = frame.QuadVertexOffset * sizeof(VertexT);

            // Safe: append-only per frame, never overwritten until next frame's BeginFrame()
            frame.QuadVertexBuffer->SetData(m_VertexBufferBase, dataSize, byteOffset);

            auto pipeline = GetOrCreatePipeline(m_ActiveMaterial->GetShader());

            m_ActiveCommandBuffer->BindPipeline(pipeline);
            m_ActiveCommandBuffer->BindShaderResourceSet(0, frame.GlobalResourceSet);
            m_ActiveCommandBuffer->BindMaterial(m_ActiveMaterial);
            m_ActiveCommandBuffer->BindVertexBuffer(frame.QuadVertexBuffer);
            m_ActiveCommandBuffer->BindIndexBuffer(m_QuadIndexBuffer);
            m_ActiveCommandBuffer->DrawIndexed(m_QuadIndexCount, 0, static_cast<int32_t>(frame.QuadVertexOffset));

            frame.QuadVertexOffset += vertexCount;
            m_Stats.DrawCalls++;
        }

        void ResetStats() { m_Stats = {}; }
        const BatchStatistics& GetStats() const { return m_Stats; }

    private:
        void StartBatch()
        {
            m_QuadIndexCount  = 0;
            m_VertexBufferPtr = m_VertexBufferBase;

            for (uint32_t i = 1; i < m_Config.MaxTextureSlots; ++i)
                m_TextureSlots[i] = nullptr;
            m_TextureSlotIndex = 1;
        }

        void NextBatch()
        {
            Flush();
            if (m_UsingDefaultMaterial)
                m_ActiveMaterial = AcquireBatchMaterial(m_Frames[m_ActiveFrameIndex]);
            StartBatch();
        }

        struct FrameData
        {
            Ref<VertexBuffer>          QuadVertexBuffer;
            Ref<UniformBuffer>         CameraUniformBuffer;
            Ref<ShaderResourceSet>     GlobalResourceSet;
            std::vector<Ref<Material>> BatchMaterials;
            uint32_t BatchMaterialIndex = 0;
            uint32_t QuadVertexOffset   = 0;
        };

        Ref<Material> AcquireBatchMaterial(FrameData& frame)
        {
            if (frame.BatchMaterialIndex >= frame.BatchMaterials.size())
            {
                auto mat = Material::Create(
                    m_Config.DefaultShader,
                    m_Config.DebugName + "_BatchMat_" + std::to_string(frame.BatchMaterialIndex)
                );
                mat->Set("u_Textures", m_WhiteTexture, 0);
                frame.BatchMaterials.push_back(mat);
            }
            return frame.BatchMaterials[frame.BatchMaterialIndex++];
        }

        Ref<RenderPipeline> GetOrCreatePipeline(const Ref<Shader>& shader)
        {
            auto it = m_PipelineCache.find(shader);
            if (it != m_PipelineCache.end())
                return it->second;

            RenderPipelineSpecification spec;
            spec.Shader     = shader;
            spec.RenderPass = m_Config.TargetRenderPass ? m_Config.TargetRenderPass : Renderer::GetSwapChainRenderPass();
            spec.Layout     = m_Config.VertexLayout;

            auto pipeline = RenderPipeline::Create(spec);
            m_PipelineCache[shader] = pipeline;
            return pipeline;
        }
    private:

        QuadBatcherConfig m_Config;
        uint32_t m_MaxVerticesPerBatch = 0;
        uint32_t m_MaxIndicesPerBatch  = 0;
        uint32_t m_MaxVerticesPerFrame = 0;

        Ref<RenderCommandBuffer> m_ActiveCommandBuffer;
        uint32_t m_ActiveFrameIndex = 0;

        Ref<IndexBuffer>             m_QuadIndexBuffer;
        Ref<RenderPipeline>          m_DefaultPipeline;
        Ref<ShaderResourceSetLayout> m_GlobalResourceSetLayout;
        Ref<Texture2D>               m_WhiteTexture;

        std::vector<FrameData> m_Frames;
        Ref<Material> m_ActiveMaterial;
        bool m_UsingDefaultMaterial = true;

        uint32_t m_QuadIndexCount = 0;
        VertexT* m_VertexBufferBase = nullptr;
        VertexT* m_VertexBufferPtr  = nullptr;

        std::vector<Ref<Texture2D>> m_TextureSlots;
        uint32_t m_TextureSlotIndex = 1;

        std::unordered_map<Ref<Shader>, Ref<RenderPipeline>> m_PipelineCache;
        BatchStatistics m_Stats;
    };
}