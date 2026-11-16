#pragma once

#include "FlyWhale/Math/Math.h"
#include "FlyWhale/UI2/Layout/UIAnchor.h"
#include "FlyWhale/Core/Core.h"
#include "FlyWhale/Renderer/Framebuffer.h"

#include <entt.hpp>

namespace FlyWhale::UI2
{

    enum class MinimumMode
    {
        Pixels,
        Ratio
    };

    struct Rect
    {
        Vector2 min;
        Vector2 max;

        Vector2 Size() const { return max - min; };
        float SizeX() const { return max.x - min.x; };
        float SizeY() const { return max.y - min.y; };
    };

    using LayoutCalculateFunc = 
        Rect(*)(entt::registry& registry, entt::entity entity, size_t childIndex);

    struct UILayoutSolverComponent
    {
        LayoutCalculateFunc CalculateChildArea = nullptr;
    };

    using RenderDrawFunc = void(*)(entt::registry& registry, entt::entity entity);

    struct UIRenderDelegateComponent
    {
        RenderDrawFunc Draw = nullptr;
    };

    struct UITagComponent
    {
        std::string Name;

        UITagComponent() = default;
        UITagComponent(const UITagComponent&) = default;
        UITagComponent(const std::string& name)
            : Name(name) {}
    };

    struct UIHierarchyComponent 
    {
        entt::entity Parent = entt::null;
        entt::entity FirstChild = entt::null;
        entt::entity NextSibling = entt::null;
        entt::entity PrevSibling = entt::null;
    };

    struct UITransformComponent
    {
        AnchorPreset AnchorPreset = AnchorPreset::BottomLeft;
        AnchorPoint AnchorPoint = { 0.0f, 0.0f, 0.0f, 0.0f};
        AnchorOffset AnchorOffset = { 0, 0, 0, 0};

        Rect LayoutRect{ {0.0f, 0.0f}, {0.0f, 0.0f} };

        Vector2 Size = { 0.0f, 0.0f };
        Vector2 MinSize = { 0.0f, 0.0f };

        Vector2 LocalPosition = { 0.0f, 0.0f };
        Vector2 AbsolutePosition = { 0.0f, 0.0f };
        
        bool LayoutDirty = true;
        bool TransformDirty = true;
    };

    struct UIRenderComponent 
    {
        Vector4 Color = {1.0f, 1.0f, 1.0f, 1.0f};
        uint32_t TextureID = 0;
        int ZIndex = 0;
    };

    // --- Widget Specific Components ---
    // ----------------------------------

    struct UIPanelComponent 
    {
        Vector4 Color = { 0.015625f, 0.1328125f, 0.2265625f, 1.0f };

        UIPanelComponent() = default;
        UIPanelComponent(const UIPanelComponent&) = default;
        UIPanelComponent(const Vector4& color)
            : Color(color) {}
    };

    struct UIViewportComponent 
    {
        Ref<Framebuffer> TargetFramebuffer;

        UIViewportComponent() = default;
        UIViewportComponent(const UIViewportComponent&) = default;
        UIViewportComponent(Ref<Framebuffer> framebuffer)
            : TargetFramebuffer(framebuffer) {}
    };

    struct UISplitContainerComponent 
    {
        bool Vertical = false;
        float SplitOffset = 0.5f;
        float GrabberThickness = 4.0f;
        float FirstMinimum = 10.0f;
        float SecondMinimum = 10.0f;
        MinimumMode MinMode = MinimumMode::Pixels;

        bool IsDragging = false;
    };
}