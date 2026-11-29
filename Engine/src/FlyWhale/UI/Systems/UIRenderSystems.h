#pragma once
#include "FlyWhale/UI/Core/UIComponents.h"
#include "FlyWhale/Renderer/RendererUI.h"
#include "FlyWhale/Renderer/Renderer2D.h"
#include "FlyWhale/Core/Log.h"

namespace FlyWhale::UI::RenderSystem
{

    static void DrawPanel(entt::registry& registry, entt::entity entity)
    {
        const auto& transform = registry.get<UITransformComponent>(entity);
        const auto& panel = registry.get<UIPanelComponent>(entity);

        Vector3 position = 
        { 
            (transform.GlobalBoundingBox.min.x + transform.GlobalBoundingBox.max.x) * 0.5f,
            (transform.GlobalBoundingBox.min.y + transform.GlobalBoundingBox.max.y) * 0.5f,
            0.0f 
        };

        if (panel.ShadowBlur > 0.0f)
        {
            RendererUI::DrawShadow(transform.GlobalBoundingBox.min, transform.Size,
                                    panel.CornerRadius, panel.ShadowBlur);
        }

        UIQuadProps props;
        props.Position        = transform.GlobalBoundingBox.min;
        props.Size            = transform.Size;
        props.Color           = panel.Color;
        props.BorderColor     = panel.BorderColor;
        props.BorderThickness = panel.BorderThickness;
        props.CornerRadius    = panel.CornerRadius;
        props.Texture         = panel.Texture;

        RendererUI::DrawQuad(props);
    }

    static void DrawViewport(entt::registry& registry, entt::entity entity)
    {

        const auto& transform = registry.get<UITransformComponent>(entity);
        const auto& viewport = registry.get<UIViewportComponent>(entity);

        /*
        const Vector2 uvs[4] = { {0, 1}, {1, 1}, {1, 0}, {0, 0} };

        const Vector3 center
        {
            (transform.GlobalBoundingBox.min.x + transform.GlobalBoundingBox.max.x) * 0.5f,
            (transform.GlobalBoundingBox.min.y + transform.GlobalBoundingBox.max.y) * 0.5f,
            0.0f
        };

        Ref<Texture2D> texture = viewport.TargetFramebuffer->GetColorAttachmentTexture2D();

        Renderer2D::DrawQuad(center, transform.Size, texture, uvs);
        */

        
        UIQuadProps props;
        props.Position     = transform.GlobalBoundingBox.min;
        props.Size         = transform.Size;
        props.Color        = { 1.0f, 1.0f, 1.0f, 1.0f };
        props.Texture      = viewport.TargetFramebuffer->GetColorAttachmentTexture2D();
        //props.Texture      = nullptr;
        props.CornerRadius = { 6.0f, 6.0f, 6.0f, 6.0f }; // Rounded editor viewport!

        // Flip OpenGL framebuffer texture vertically for Y-down UI space
        props.TexCoords[0] = { 0.0f, 1.0f };
        props.TexCoords[1] = { 1.0f, 1.0f };
        props.TexCoords[2] = { 1.0f, 0.0f };
        props.TexCoords[3] = { 0.0f, 0.0f };
        
        //FW_CORE_TRACE("DRAW VIEWPORT");


        RendererUI::DrawQuad(props);
    }

    static void DrawSplitContainer(entt::registry& registry, entt::entity entity)
    {
        
    }
}