#include "fwpch.h"
#include "RendererUI.h"

#include "QuadBatcher.h"

namespace FlyWhale
{

    struct UIQuadVertex
    {
        Vector3 Position;        // Screen-space pixel position (x, y, z)
        Vector4 Color;           // Fill color (RGBA)
        Vector4 BorderColor;     // Stroke/border color (RGBA)
        Vector2 TexCoord;        // 0..1 UVs for textures/viewports
        Vector2 LocalPosition;   // Pixel offset from quad center: [-Size/2, +Size/2]
        Vector2 Size;            // Quad width and height in pixels
        Vector4 CornerRadius;    // Per-corner radius in pixels: (TopRight, BottomRight, TopLeft, BottomLeft)
        Vector4 ClipRect;        // (minX, minY, maxX, maxY) in screen pixels
        float BorderThickness;   // Border width in pixels (0 = no border)
        float Softness;          // Edge blur in pixels (0 = crisp AA, >0 = drop shadow)
        float TexIndex;          // 0 = WhiteTexture, 1..31 = bound texture slot
        float RenderMode;        // 0 = SDF Rect/Image, 1 = MSDF Text (future-proofing)
    };

    static QuadBatcher<UIQuadVertex> s_UIBatcher;
    static std::vector<Vector4>      s_ClipRectStack;

    void RendererUI::Init()
    {
        QuadBatcherConfig config;
        config.DebugName        = "RendererUI";
        config.MaxQuadsPerBatch = 10000;
        config.MaxQuadsPerFrame = 40000;
        config.MaxTextureSlots  = 32;
        config.DefaultShader    = Shader::Create("engine://shaders/RendererUI.slang");
        config.TargetRenderPass = Renderer::GetSwapChainRenderPass();
        config.VertexLayout     = {
            { ShaderDataType::Float3, "a_Position" },
            { ShaderDataType::Float4, "a_Color" },
            { ShaderDataType::Float4, "a_BorderColor" },
            { ShaderDataType::Float2, "a_TexCoord" },
            { ShaderDataType::Float2, "a_LocalPosition" },
            { ShaderDataType::Float2, "a_Size" },
            { ShaderDataType::Float4, "a_CornerRadius" },
            { ShaderDataType::Float4, "a_ClipRect" },
            { ShaderDataType::Float,  "a_BorderThickness" },
            { ShaderDataType::Float,  "a_Softness" },
            { ShaderDataType::Float,  "a_TexIndex" },
            { ShaderDataType::Float,  "a_RenderMode" }
        };
        s_UIBatcher.Init(config);
    }

    void RendererUI::Shutdown()
    {
        s_ClipRectStack.clear();
        s_UIBatcher.Shutdown();
    }

    void RendererUI::BeginFrame(uint32_t frameIndex)
    {
        s_UIBatcher.BeginFrame(frameIndex);
    }


    void RendererUI::BeginScene(const Ref<RenderCommandBuffer>& commandBuffer, const Matrix4& projectionMatrix)
    {
        FW_PROFILE_FUNCTION();
        
        s_ClipRectStack.clear();
        s_ClipRectStack.push_back({ -1e9f, -1e9f, 1e9f, 1e9f });
        s_UIBatcher.BeginScene(commandBuffer, projectionMatrix);
    }

    void RendererUI::EndScene()
    {
        s_UIBatcher.EndScene();
    }

    void RendererUI::Flush()
    {
        s_UIBatcher.Flush();
    }

    void RendererUI::PushClipRect(const Vector4& clipRect, bool intersectWithCurrent)
    {
        if (intersectWithCurrent && !s_ClipRectStack.empty())
        {
            const Vector4& current = s_ClipRectStack.back();
            Vector4 intersected = {
                std::max(current.x, clipRect.x),
                std::max(current.y, clipRect.y),
                std::min(current.z, clipRect.z),
                std::min(current.w, clipRect.w)
            };
            s_ClipRectStack.push_back(intersected);
        }
        else
        {
            s_ClipRectStack.push_back(clipRect);
        }
    }

    void RendererUI::PopClipRect()
    {
        if (s_ClipRectStack.size() > 1)
            s_ClipRectStack.pop_back();
    }

    void RendererUI::DrawQuad(const UIQuadProps& props)
    {
        s_UIBatcher.EnsureDefaultMaterial();
        float texIndex = s_UIBatcher.FindOrAddTextureSlot(props.Texture);
        const Vector4& clipRect = s_ClipRectStack.back();

        float pad = props.Softness > 0.0f ? props.Softness * 0.5f : 0.0f;
        Vector2 halfSize = props.Size * 0.5f;
        Vector2 center   = props.Position + halfSize;

        const Vector2 localOffsets[4] = {
            { -halfSize.x - pad, -halfSize.y - pad },
            {  halfSize.x + pad, -halfSize.y - pad },
            {  halfSize.x + pad,  halfSize.y + pad },
            { -halfSize.x - pad,  halfSize.y + pad }
        };

        UIQuadVertex* verts = s_UIBatcher.AllocateQuadVertices();
        for (int i = 0; i < 4; ++i)
        {
            verts[i].Position        = { center.x + localOffsets[i].x, center.y + localOffsets[i].y, props.ZOrder };
            verts[i].Color           = props.Color;
            verts[i].BorderColor     = props.BorderColor;
            verts[i].TexCoord        = props.TexCoords[i];
            verts[i].LocalPosition   = localOffsets[i];
            verts[i].Size            = props.Size;
            verts[i].CornerRadius    = props.CornerRadius;
            verts[i].ClipRect        = clipRect;
            verts[i].BorderThickness = props.BorderThickness;
            verts[i].Softness        = props.Softness;
            verts[i].TexIndex        = texIndex;
            verts[i].RenderMode      = 0.0f;
        }
    }

    void RendererUI::DrawShadow(const Vector2& position, const Vector2& size, const Vector4& cornerRadius,
                            float blurRadius, const Vector2& offset,
                            const Vector4& shadowColor)
    {
        UIQuadProps shadow;
        shadow.Position = position + offset;
        shadow.Size = size;
        shadow.Color = shadowColor;
        shadow.CornerRadius = cornerRadius;
        shadow.Softness = blurRadius;
        DrawQuad(shadow);
    }


    void RendererUI::DrawQuad(const Vector2& position, const Vector2& size, const Vector4& color)
    {
        UIQuadProps props;
        props.Position = position;
        props.Size     = size;
        props.Color    = color;
        DrawQuad(props);
    }

    void RendererUI::DrawQuad(const Vector2& position, const Vector2& size, Ref<Texture2D> texture)
    {
        UIQuadProps props;
        props.Position = position;
        props.Size     = size;
        props.Texture  = texture;
        DrawQuad(props);
    }

}