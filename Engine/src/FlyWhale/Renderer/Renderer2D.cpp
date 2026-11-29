#include "fwpch.h"
#include "Renderer2D.h"

#include "QuadBatcher.h"

namespace FlyWhale
{

    struct QuadVertex
    {
        Vector3 Position;
        Vector4 Color;
        Vector2 TexCoord;
        float TexIndex;
        float TilingFactor;
        // TODO: textureID, maskId or smth
    };
    
    static QuadBatcher<QuadVertex> s_Batcher;
    static constexpr Vector4 s_QuadVertexPositions[4] = {
        { -0.5f, -0.5f, 0.0f, 1.0f },
        {  0.5f, -0.5f, 0.0f, 1.0f },
        {  0.5f,  0.5f, 0.0f, 1.0f },
        { -0.5f,  0.5f, 0.0f, 1.0f }
    };

    void Renderer2D::Init()
    {
        FW_PROFILE_FUNCTION();

        QuadBatcherConfig config;
        config.DebugName = "Renderer2D";
        config.MaxQuadsPerBatch = 20000;
        config.MaxQuadsPerFrame = 100000;
        config.MaxTextureSlots = 32;
        config.DefaultShader = Shader::Create("engine://shaders/Renderer2D.slang");
        config.TargetRenderPass = Renderer::GetSwapChainRenderPass();
        config.VertexLayout     = {
            { ShaderDataType::Float3, "a_Position" },
            { ShaderDataType::Float4, "a_Color" },
            { ShaderDataType::Float2, "a_TexCoord" },
            { ShaderDataType::Float,  "a_TexIndex" },
            { ShaderDataType::Float,  "a_TilingFactor" }
        };
        s_Batcher.Init(config);
    }

    void Renderer2D::Shutdown()
    {
        FW_PROFILE_FUNCTION();

        s_Batcher.Shutdown();
    }

    void Renderer2D::BeginFrame(uint32_t frameIndex)
    {
        s_Batcher.BeginFrame(frameIndex);
    }

    void Renderer2D::BeginScene(const Ref<RenderCommandBuffer>& commandBuffer, const Camera& camera, const Matrix4& transform)
    {
        FW_PROFILE_FUNCTION();

        Matrix4 vp = camera.GetProjection() * Math::Inverse(transform);
        s_Batcher.BeginScene(commandBuffer, vp);
    }

    void Renderer2D::BeginScene(const Ref<RenderCommandBuffer>& commandBuffer, const Editor2DCamera& camera)
    {
        FW_PROFILE_FUNCTION();                                                                                                                                                                                                          

        s_Batcher.BeginScene(commandBuffer, camera.GetViewProjectionMatrix());
    }

    void Renderer2D::EndScene()
    {
        FW_PROFILE_FUNCTION();

        s_Batcher.EndScene();
    }

    void Renderer2D::Flush()
    {
        s_Batcher.Flush();
    }

    void Renderer2D::SubmitQuad(const Matrix4& transform, const Vector4& color, const Vector2* texCoords, float texIndex, float tilingFactor)
    {
        QuadVertex* verts = s_Batcher.AllocateQuadVertices();
        for (int i = 0; i < 4; ++i)
        {
            verts[i].Position     = transform * s_QuadVertexPositions[i];
            verts[i].Color        = color;
            verts[i].TexCoord     = texCoords[i];
            verts[i].TexIndex     = texIndex;
            verts[i].TilingFactor = tilingFactor;
        }
    }

    void Renderer2D::ResetStats()
    {
        s_Batcher.ResetStats();
    }

    BatchStatistics Renderer2D::GetStats()
    {
        return s_Batcher.GetStats();
    }

    // Primitives
    void Renderer2D::DrawQuad(const Vector2& position, const Vector2& size, const Vector4& color)
    {
        DrawQuad({ position.x, position.y, 0.0f }, size, color);
    }

    void Renderer2D::DrawQuad(const Vector3& position, const Vector2& size, const Vector4& color)
    {
        FW_PROFILE_FUNCTION();

        Matrix4 transform = Math::Translate(Matrix4(1.0f), position)
                          * Math::Scale(Matrix4(1.0f), { size.x, size.y, 1.0f });

        DrawQuad(transform, color);
    }

    void Renderer2D::DrawQuad(const Vector2& position, const Vector2& size, const Ref<Texture2D>& texture, float tilingFactor, const Vector4& tintColor)
    {
        DrawQuad({ position.x, position.y, 0.0f }, size, texture, tilingFactor, tintColor);
    }

    void Renderer2D::DrawQuad(const Vector3& position, const Vector2& size, const Ref<Texture2D>& texture, float tilingFactor, const Vector4& tintColor)
    {
        FW_PROFILE_FUNCTION();

        Matrix4 transform = Math::Translate(Matrix4(1.0f), position)
                          * Math::Scale(Matrix4(1.0f), { size.x, size.y, 1.0f });

        DrawQuad(transform, texture, tilingFactor, tintColor);
    }

    void Renderer2D::DrawQuad(const Vector2& position, const Vector2& size, const Ref<Texture2D>& texture, const Vector2* texCoords, float tilingFactor, const Vector4& tintColor)
    {
        DrawQuad({ position.x, position.y, 0.0f }, size, texture, texCoords, tilingFactor, tintColor);
    }

    void Renderer2D::DrawQuad(const Vector3& position, const Vector2& size, const Ref<Texture2D>& texture, const Vector2* texCoords, float tilingFactor, const Vector4& tintColor)
    {
        FW_PROFILE_FUNCTION();

        s_Batcher.EnsureDefaultMaterial();

        Matrix4 transform = Math::Translate(Matrix4(1.0f), position)
            * Math::Scale(Matrix4(1.0f), { size.x, size.y, 1.0f });
        float textureIndex = s_Batcher.FindOrAddTextureSlot(texture);
        SubmitQuad(transform, tintColor, texCoords, textureIndex, tilingFactor);
    }

    void Renderer2D::DrawQuad(const Vector2& position, const Vector2& size, const Ref<SubTexture2D>& subTexture, float tilingFactor, const Vector4& tintColor)
    {
        DrawQuad({ position.x, position.y, 0.0f }, size, subTexture, tilingFactor, tintColor);
    }

    void Renderer2D::DrawQuad(const Vector3& position, const Vector2& size, const Ref<SubTexture2D>& subTexture, float tilingFactor, const Vector4& tintColor)
    {
        FW_PROFILE_FUNCTION();

        Matrix4 transform = Math::Translate(Matrix4(1.0f), position)
                          * Math::Scale(Matrix4(1.0f), { size.x, size.y, 1.0f });

        DrawQuad(transform, subTexture, tilingFactor, tintColor);
    }

    void Renderer2D::DrawQuad(const Matrix4& transform, const Vector4& color)
    {
        FW_PROFILE_FUNCTION();

        constexpr Vector2 textureCoords[] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } };
        s_Batcher.EnsureDefaultMaterial();
        SubmitQuad(transform, color, textureCoords, 0.0f, 1.0f);
    }

    void Renderer2D::DrawQuad(const Matrix4& transform, const Ref<Texture2D>& texture, float tilingFactor, const Vector4& tintColor)
    {
        FW_PROFILE_FUNCTION();

        constexpr Vector2 texCoords[4] = { {0,0}, {1,0}, {1,1}, {0,1} };
        s_Batcher.EnsureDefaultMaterial();
        float texIndex = s_Batcher.FindOrAddTextureSlot(texture);
        SubmitQuad(transform, tintColor, texCoords, texIndex, tilingFactor);
    }

    void Renderer2D::DrawQuad(const Matrix4& transform, const Ref<SubTexture2D>& subTexture, float tilingFactor, const Vector4& tintColor)
    {
        FW_PROFILE_FUNCTION();

        s_Batcher.EnsureDefaultMaterial();
        float textureIndex = s_Batcher.FindOrAddTextureSlot(subTexture->GetTexture());
        SubmitQuad(transform, tintColor, subTexture->GetTexCoords(), textureIndex, tilingFactor);
    }

    void Renderer2D::DrawQuad(const Matrix4& transform, const Ref<Material>& material, const Vector4& tintColor)
    {
        FW_PROFILE_FUNCTION();

        constexpr Vector2 texCoords[4] = { {0,0}, {1,0}, {1,1}, {0,1} };
        s_Batcher.SetMaterial(material);
        SubmitQuad(transform, tintColor, texCoords, 0.0f, 1.0f);
    }


    // --- Rotated Primitives ---
    // --------------------------

    void Renderer2D::DrawRotatedQuad(const Vector2& position, const Vector2& size, float rotation, const Vector4& color)
    {
        DrawRotatedQuad({ position.x, position.y, 0.0f }, size, rotation, color);
    }

    void Renderer2D::DrawRotatedQuad(const Vector3& position, const Vector2& size, float rotation, const Vector4& color)
    {
        FW_PROFILE_FUNCTION();

        Matrix4 transform = Math::Translate(Matrix4(1.0f), position)
            * Math::Rotate(Matrix4(1.0f), Math::Radians(rotation), { 0.0f, 0.0f, 1.0f })
            * Math::Scale(Matrix4(1.0f), { size.x, size.y, 1.0f });
        DrawQuad(transform, color);
    }

    void Renderer2D::DrawRotatedQuad(const Vector2& position, const Vector2& size, float rotation, const Ref<Texture2D>& texture, float tilingFactor, const Vector4& tintColor)
    {
        DrawRotatedQuad({ position.x, position.y, 0.0f }, size, rotation, texture, tilingFactor, tintColor);
    }

    void Renderer2D::DrawRotatedQuad(const Vector3& position, const Vector2& size, float rotation, const Ref<Texture2D>& texture, float tilingFactor, const Vector4& tintColor)
    {
        FW_PROFILE_FUNCTION();

        Matrix4 transform = Math::Translate(Matrix4(1.0f), position)
            * Math::Rotate(Matrix4(1.0f), Math::Radians(rotation), { 0.0f, 0.0f, 1.0f })
            * Math::Scale(Matrix4(1.0f), { size.x, size.y, 1.0f });
        DrawQuad(transform, texture, tilingFactor, tintColor);
    }

    void Renderer2D::DrawRotatedQuad(const Vector2& position, const Vector2& size, float rotation, const Ref<SubTexture2D>& subTexture, float tilingFactor, const Vector4& tintColor)
    {
        DrawRotatedQuad({ position.x, position.y, 0.0f }, size, rotation, subTexture, tilingFactor, tintColor);
    }

    void Renderer2D::DrawRotatedQuad(const Vector3& position, const Vector2& size, float rotation, const Ref<SubTexture2D>& subTexture, float tilingFactor, const Vector4& tintColor)
    {
        FW_PROFILE_FUNCTION();

        Matrix4 transform = Math::Translate(Matrix4(1.0f), position)
            * Math::Rotate(Matrix4(1.0f), Math::Radians(rotation), { 0.0f, 0.0f, 1.0f })
            * Math::Scale(Matrix4(1.0f), { size.x, size.y, 1.0f });
        DrawQuad(transform, subTexture, tilingFactor, tintColor);
    }
}