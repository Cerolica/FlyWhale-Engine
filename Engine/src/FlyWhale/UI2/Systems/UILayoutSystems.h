#pragma once
#include "FlyWhale/UI2/Core/UIComponents.h"

namespace FlyWhale::UI2::LayoutSystem
{
    static Rect CalculateSplitContainerChildArea(entt::registry& registry, entt::entity entity, size_t childIndex)
    {
        const auto& transform = registry.get<UITransformComponent>(entity);
        const auto& split = registry.get<UISplitContainerComponent>(entity);
        // Currently only support having 2 children(average family plan in Vietnam)
        if (childIndex > 1) return transform.LayoutRect;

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
            const float dividerX = transform.LayoutRect.min.x + splitPosition;

            if (childIndex == 0)
            {
                return { transform.LayoutRect.min, { dividerX - grabber * 0.5f, transform.LayoutRect.max.y } };
            }
            else
            {
                return { { dividerX + grabber * 0.5f, transform.LayoutRect.min.y }, transform.LayoutRect.max };
            }
        }
        else
        {
            const float dividerY = transform.LayoutRect.min.y + splitPosition;

            if (childIndex == 0)
            {
                return { transform.LayoutRect.min, { transform.LayoutRect.max.x, dividerY - grabber * 0.5f } };
            }
            else
            {
                return { { transform.LayoutRect.min.x, dividerY + grabber * 0.5f }, transform.LayoutRect.max };
            }
        }
    }
}