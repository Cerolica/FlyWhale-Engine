#pragma once
#include "FlyWhale/UI2/Core/UIComponents.h"
#include "FlyWhale/Renderer/Renderer2D.h"

namespace FlyWhale::UI2::RenderSystem
{

    static void DrawPanel(entt::registry& registry, entt::entity entity)
    {
        const auto& transform = registry.get<UITransformComponent>(entity);
        const auto& panel = registry.get<UIPanelComponent>(entity);

        Vector3 position = { transform.AbsolutePosition.x + transform.Size.x * 0.5f,
                             transform.AbsolutePosition.y + transform.Size.y * 0.5f,
                             0.0f };
        
        Renderer2D::DrawQuad(position, transform.Size, panel.Color);
    }

    static void DrawViewport(entt::registry& registry, entt::entity entity)
    {
        const auto& transform = registry.get<UITransformComponent>(entity);
        const auto& viewport = registry.get<UIViewportComponent>(entity);

        Ref<Texture2D> texture = viewport.TargetFramebuffer->GetColorAttachmentTexture2D();

        // IMPORTANT: OpenGL textures are rendered upside down in UI space. 
        // Must pass custom UVs (or a negative scale/rotation) to flip it right-side up.
        const Vector2 uvs[4] = { {0, 1}, {1, 1}, {1, 0}, {0, 0} };

        const Vector3 center
        {
            transform.AbsolutePosition.x + transform.Size.x * 0.5f,
            transform.AbsolutePosition.y + transform.Size.y * 0.5f,
            0.0f
        };

        Renderer2D::DrawQuad(center, transform.Size, texture, uvs);
    }

    static void DrawSplitContainer(entt::registry& registry, entt::entity entity)
    {
        
    }
}