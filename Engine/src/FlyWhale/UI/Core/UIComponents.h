#pragma once

#include "FlyWhale/Math/Math.h"
#include "FlyWhale/UI/Layout/UIAnchor.h"
#include "FlyWhale/Core/Core.h"
#include "FlyWhale/Renderer/Framebuffer.h"

#include <entt.hpp>

namespace FlyWhale::UI
{
    // Enums & Core Types
    // ------------------

    class Widget;

    enum class MinimumMode
    {
        Pixels,
        Ratio
    };

    // Bitmask for layout behavior inside containers (HBox, VBox)
    enum class SizeFlags : uint8_t 
    {
        Fill   = 1 << 0, // Expand to fill available space
        Expand = 1 << 1, // Push other elements away
        ShrinkCenter = 1 << 2
    };

    struct Rect
    {
        Vector2 min;
        Vector2 max;

        Vector2 Size() const { return max - min; };
        float SizeX() const { return max.x - min.x; };
        float SizeY() const { return max.y - min.y; };
    };

    using MinimumSizeCalculateFunc = Vector2(*)(entt::registry& registry, entt::entity entity);

    struct UIMinimumSizeSolverComponent
    {
        MinimumSizeCalculateFunc CalculateMinimumSize = nullptr;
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

    struct UIWidgetComponent
    {
        Widget* Instance = nullptr;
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
        Vector2 Size = { 0.0f, 0.0f };
        Vector2 Position = { 0.0f, 0.0f };
        float Rotation  = 0.0f;
        Vector2 Scale = { 1.0f, 1.0f };
        Vector2 PivotOffset = { 0.0f, 0.0f };
        Vector2 PivotOffsetRatio = { 0.0f, 0.0f };

        Rect GlobalBoundingBox = { { 0.0f, 0.0f }, { 0.0f, 0.0f } };

        Rect GlobalClipRect = { { 0.0f, 0.0f }, { 0.0f, 0.0f } };

        int Depth = 0;

        bool TransformDirty = false;
    };

    enum class LayoutMode{
        Position,
        Anchors
    };

    struct UILayoutComponent
    {
        Vector2 CustomMinimumSize = { 0.0f, 0.0f };
        Vector2 CustomMaximumSize = { -1.0f, -1.0f };

        bool PropagateMaximumSize = false;
        bool ClipContents = false;

        LayoutMode UILayoutMode = LayoutMode::Position;

        // Anchor preset
        // -------------
        AnchorPreset AnchorPreset = AnchorPreset::BottomLeft;

        AnchorPoint AnchorPoint = { 0.0f, 0.0f, 0.0f, 0.0f};
        AnchorOffset AnchorOffset = { 0, 0, 0, 0};
        // -------------

        uint8_t HorizontalFlags = 0; // Uses SizeFlags enum
        uint8_t VerticalFlags = 0;


        bool LayoutDirty = false;
        bool MinimumSizeChanged = false;
    };

    struct UIRenderComponent 
    {
        Vector4 Color = {1.0f, 1.0f, 1.0f, 1.0f};
        uint32_t TextureID = 0;
        int ZIndex = 0;
    };

    struct UIVisibilityComponent
    {
        bool IsVisible = true;
        bool InheritedVisibility = true;
    };

    struct UIZIndexComponent
    {
        int LocalZ;
        int GlobalZ;
    };

    struct UITintColor
    {
        Vector4 Color = { 1.0f, 1.0f, 1.0f, 1.0f };
        Vector4 InheritedColor = { 1.0f, 1.0f, 1.0f, 1.0f };
    };

    // --- Widget Specific Components ---
    // ----------------------------------

    struct UIPanelComponent 
    {
        Ref<Texture2D> Texture = nullptr;
        Vector4 Color          = { 0.11f, 0.12f, 0.15f, 1.0f }; // Modern dark slate
        Vector4 BorderColor    = { 0.25f, 0.27f, 0.32f, 1.0f };
        Vector4 CornerRadius   = { 6.0f, 6.0f, 6.0f, 6.0f };
        float   BorderThickness = 1.0f;
        float   ShadowBlur      = 0.0f;
        //Vector4 Color = { 0.015625f, 0.1328125f, 0.2265625f, 1.0f };

        UIPanelComponent() = default;
        UIPanelComponent(const UIPanelComponent&) = default;
        UIPanelComponent(const Vector4& color) : Color(color) {}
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
        bool Resizeable = true;
        bool Vertical = false;
        float SplitOffset = 0.5f;
        // TODO: separate grabber thickness with render grabber size
        // so when it hover near enough it can resize with out
        // worrying about other stuff
        float GrabberThickness = 4.0f;
        float FirstMinimum = 10.0f;
        float SecondMinimum = 10.0f;
        MinimumMode MinMode = MinimumMode::Pixels;

        bool IsDragging = false;
    };
}