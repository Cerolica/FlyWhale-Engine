#pragma once

#include "FlyWhale/Renderer/Texture.h"

#include "FlyWhale/Math/Math.h"
#include "RenderCommandBuffer.h"

namespace FlyWhale
{

    struct UIQuadProps
    {
        Vector2 Position        = { 0.0f, 0.0f }; // Top-Left in screen pixels
        Vector2 Size            = { 0.0f, 0.0f }; // Width, Height in pixels
        Vector4 Color           = { 1.0f, 1.0f, 1.0f, 1.0f };

        Vector4 CornerRadius    = { 0.0f, 0.0f, 0.0f, 0.0f }; // (TR, BR, TL, BL)
        Vector4 BorderColor     = { 0.0f, 0.0f, 0.0f, 0.0f };
        float   BorderThickness = 0.0f;
        float   Softness        = 0.0f; // 0 = crisp AA, >0 = drop shadow blur

        Ref<Texture2D> Texture  = nullptr;
        Vector2 TexCoords[4]    = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } };
        float   ZOrder          = 0.0f;
    };

    class RendererUI
    {
    public:
        static void Init();
        static void Shutdown();

        static void BeginFrame(uint32_t frameIndex);

        static void BeginScene(const Ref<RenderCommandBuffer>& commandBuffer, const Matrix4& projectionMatrix);
        static void EndScene();
        static void Flush();

        // Clip Rect Stack: (minX, minY, maxX, maxY) in screen pixels
        static void PushClipRect(const Vector4& clipRect, bool intersectWithCurrent = true);
        static void PopClipRect();

        // Core Modern UI Draw Calls
        static void DrawQuad(const UIQuadProps& props);
        static void DrawShadow(const Vector2& position, const Vector2& size, const Vector4& cornerRadius,
                               float blurRadius, const Vector2& offset = { 0.0f, 4.0f },
                               const Vector4& shadowColor = { 0.0f, 0.0f, 0.0f, 0.35f });

        // Convenience overloads
        static void DrawQuad(const Vector2& position, const Vector2& size, const Vector4& color);
        static void DrawQuad(const Vector2& position, const Vector2& size, Ref<Texture2D> texture);
    };
}