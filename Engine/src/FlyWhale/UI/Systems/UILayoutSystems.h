#pragma once
#include "FlyWhale/UI/Core/UIComponents.h"

namespace FlyWhale::UI::LayoutSystem
{
    static Vector2 CalculateSplitContainerMinimumSize(entt::registry& registry, entt::entity entity)
    {
        auto& hierarchy = registry.get<UIHierarchyComponent>(entity);
        auto& layout = registry.get<UILayoutComponent>(entity);

        if (hierarchy.FirstChild != entt::null && 
            registry.get<UIHierarchyComponent>(hierarchy.FirstChild).NextSibling != entt::null)
        {
            auto& firstChildHierarchy = registry.get<UIHierarchyComponent>(hierarchy.FirstChild);

            auto& firstChildLayout = registry.get<UILayoutComponent>(hierarchy.FirstChild);
            auto& secondChildLayout = registry.get<UILayoutComponent>(firstChildHierarchy.NextSibling);

            return Vector2(std::max(layout.CustomMinimumSize.x, 
                                    firstChildLayout.CustomMinimumSize.x + secondChildLayout.CustomMinimumSize.x),
                           std::max(layout.CustomMinimumSize.y, 
                                    firstChildLayout.CustomMinimumSize.y + secondChildLayout.CustomMinimumSize.y));
        }

        return layout.CustomMinimumSize;
    }

    static Rect CalculateSplitContainerChildArea(entt::registry& registry, entt::entity entity, size_t childIndex)
    {
        const auto& transform = registry.get<UITransformComponent>(entity);
        const auto& split = registry.get<UISplitContainerComponent>(entity);
        // Currently only support having 2 children(average family plan in Vietnam)
        if (childIndex > 1) return { { 0.0f, 0.0f }, transform.Size };

        const float extent = split.Vertical ? transform.Size.y : transform.Size.x;
        const float grabber = std::min(split.GrabberThickness, extent);
        
        const float paneSpace = std::max(0.0f, extent - grabber);

        float firstMinimum = 0.0f;
        float secondMinimum = 0.0f;

        // Calculate Split position
        // ------------------------
        if (split.MinMode == MinimumMode::Ratio)
        {
            // The minimum shrink with the available window size.
            firstMinimum = split.FirstMinimum * paneSpace;
            secondMinimum = split.SecondMinimum * paneSpace;
        }
        else
        {
            // Preserve the requested pixel ratio when there isn't enough room
            // for both. At normal sizes, scale is 1 and these remain pixel minima.
            const float requestedTotal = split.FirstMinimum + split.SecondMinimum;
            const float scale = requestedTotal > paneSpace && requestedTotal > 0.0f
                ? paneSpace / requestedTotal
                : 1.0f;

            firstMinimum = split.FirstMinimum * scale;
            secondMinimum = split.SecondMinimum * scale;
        }

        const float minCenter = firstMinimum + grabber * 0.5f;
        const float maxCenter = extent - secondMinimum - grabber * 0.5f;

        // Nothing too complicated if you know what I mean(idk what I mean)
        const float splitPosition = std::clamp(extent * split.SplitOffset, minCenter, std::max(minCenter, maxCenter));

        // Create layout rect for child
        // ----------------------------
        if (!split.Vertical)
        {
            if (childIndex == 0)
            {
                return { { 0.0f, 0.0f }, { splitPosition - grabber * 0.5f, transform.Size.y } };
            }
            else
            {
                return { { splitPosition + grabber * 0.5f, 0.0f }, transform.Size };
            }
        }
        else
        {
            if (childIndex == 0)
            {
                return { { 0.0f, 0.0f }, { transform.Size.x, splitPosition - grabber * 0.5f } };
            }
            else
            {
                return { { 0.0f, splitPosition + grabber * 0.5f }, transform.Size };
            }
        }
    }
}