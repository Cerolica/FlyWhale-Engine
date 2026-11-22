#pragma once
#include "FlyWhale/UI/Core/UIComponents.h"
#include "FlyWhale/Renderer/Renderer2D.h"

namespace FlyWhale::UI::RenderSystem
{

    static void DrawPanel(entt::registry& registry, entt::entity entity)
    {
        const auto& layout = registry.get<UILayoutComponent>(entity);
        const auto& transform = registry.get<UITransformComponent>(entity);
        const auto& panel = registry.get<UIPanelComponent>(entity);

        Vector3 position = 
        { 
            (transform.GlobalBoundingBox.min.x + transform.GlobalBoundingBox.max.x) * 0.5f,
            (transform.GlobalBoundingBox.min.y + transform.GlobalBoundingBox.max.y) * 0.5f,
            0.0f 
        };
        
        Renderer2D::DrawQuad(position, transform.Size, panel.Color);
    }

    static void DrawViewport(entt::registry& registry, entt::entity entity)
    {
        const auto& layout = registry.get<UILayoutComponent>(entity);
        const auto& transform = registry.get<UITransformComponent>(entity);
        const auto& viewport = registry.get<UIViewportComponent>(entity);

        Ref<Texture2D> texture = viewport.TargetFramebuffer->GetColorAttachmentTexture2D();

        // IMPORTANT: OpenGL textures are rendered upside down in UI space. 
        // Must pass custom UVs (or a negative scale/rotation) to flip it right-side up.
        const Vector2 uvs[4] = { {0, 1}, {1, 1}, {1, 0}, {0, 0} };

        const Vector3 center
        {
            (transform.GlobalBoundingBox.min.x + transform.GlobalBoundingBox.max.x) * 0.5f,
            (transform.GlobalBoundingBox.min.y + transform.GlobalBoundingBox.max.y) * 0.5f,
            0.0f
        };

        Renderer2D::DrawQuad(center, transform.Size, texture, uvs);
    }

    static void DrawSplitContainer(entt::registry& registry, entt::entity entity)
    {
        
    }
}