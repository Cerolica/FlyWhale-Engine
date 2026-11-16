#include "fwpch.h"
#include "UISplitContainer.h"
#include "FlyWhale/UI2/Systems/UILayoutSystems.h"
#include "FlyWhale/Core/Application.h"

namespace FlyWhale::UI2
{

    SplitContainer::SplitContainer(const std::string& name, Canvas* canvas)
        : Container(name, canvas)
    {
        AddComponent<UISplitContainerComponent>();
        AddComponent<UILayoutSolverComponent>(UILayoutSolverComponent{ &LayoutSystem::CalculateSplitContainerChildArea });
    }

    void SplitContainer::OnEvent(Event& e)
    {
        Container::OnEvent(e);

        if (e.IsInCategory(EventCategoryMouse))
        {
            EventDispatcher dispatcher(e);

            dispatcher.Dispatch<MouseButtonPressedEvent>([this](MouseButtonPressedEvent& e) 
            {
                // Might add posx and posy for mouse button event(or not)
                const Vector2 mousePos = { Input::GetMouseX(), Input::GetMouseY() };
                if (e.GetMouseButton() == FW_MOUSE_BUTTON_LEFT && IsMouseOverGrabber(mousePos))
                {
                    auto& scc = GetComponent<UISplitContainerComponent>();
                    scc.IsDragging = true;
                    return true; // Consume the event(very delicious!)
                }

                return false;
            });

            dispatcher.Dispatch<MouseButtonReleasedEvent>([this](MouseButtonReleasedEvent& e) 
            {
                if (e.GetMouseButton() == FW_MOUSE_BUTTON_LEFT)
                {
                    auto& scc = GetComponent<UISplitContainerComponent>();
                    scc.IsDragging = false;
                    return true;
                }
                
                return false;
            });

            dispatcher.Dispatch<MouseMovedEvent>([this](MouseMovedEvent& e) 
            {
                auto& scc = GetComponent<UISplitContainerComponent>();
                auto& transform = GetComponent<UITransformComponent>();
                const Vector2 mousePos = { e.GetX(), e.GetY() };

                if (IsMouseOverGrabber(mousePos))
                {
                    Application::Get().GetWindow().SetCursor(
                        scc.Vertical ? CursorType::VResize : CursorType::HResize);
                }
                else
                {
                    Application::Get().GetWindow().SetCursor(CursorType::Arrow);
                }

                if (scc.IsDragging)
                {
                    const float extent = scc.Vertical? transform.Size.y : transform.Size.x;
                    if (extent > 0.0f)
                    {
                        const float localPosition = scc.Vertical ?
                            e.GetY() - transform.AbsolutePosition.y :
                            e.GetX() - transform.AbsolutePosition.x;
                        
                        SetSplitOffset(localPosition / extent);
                    }
                    MarkLayoutDirty();
                    return true;
                }

                return false;
            });
        }
    }

    float SplitContainer::GetSplitPosition() const
    {
        auto& scc = GetComponent<UISplitContainerComponent>();
        auto& transform = GetComponent<UITransformComponent>();

        const float extent = scc.Vertical ? transform.Size.y : transform.Size.x;
        if (extent <= 0.0f) return 0.0f;
        
        const float grabber = std::min(scc.GrabberThickness, extent);
        const float paneSpace = std::max(0.0f, extent - grabber);

        float firstMinimum = 0.0f;
        float secondMinimum = 0.0f;

        if (scc.MinMode == MinimumMode::Ratio)
        {
            // The minimum shrink with the available window size.
            firstMinimum = scc.FirstMinimum * paneSpace;
            secondMinimum = scc.SecondMinimum * paneSpace;
        }
        else
        {
            // Preserve the requested pixel ratio when there isn't enough room
            // for both. At normal sizes, scale is 1 and these remain pixel minima.
            const float requestedTotal = scc.FirstMinimum + scc.SecondMinimum;
            const float scale = requestedTotal > paneSpace && requestedTotal > 0.0f
                ? paneSpace / requestedTotal
                : 1.0f;

            firstMinimum = scc.FirstMinimum * scale;
            secondMinimum = scc.SecondMinimum * scale;
        }

        const float minCenter = firstMinimum + grabber * 0.5f;
        const float maxCenter = extent - secondMinimum - grabber * 0.5f;

        // Nothing too complicated if you know what I mean(idk what I mean)
        return std::clamp(extent * scc.SplitOffset, minCenter, std::max(minCenter, maxCenter));
    }

    bool SplitContainer::IsMouseOverGrabber(const Vector2& mousePos) const
    {
        auto& scc = GetComponent<UISplitContainerComponent>();
        auto& transform = GetComponent<UITransformComponent>();

        const float splitPosition = GetSplitPosition();

        if (!scc.Vertical)
        {
            const float dividerX = transform.AbsolutePosition.x + splitPosition;
            return mousePos.x >= dividerX - (scc.GrabberThickness / 2.0f) &&
                   mousePos.x <= dividerX + (scc.GrabberThickness / 2.0f) &&
                   mousePos.y >= transform.AbsolutePosition.y &&
                   mousePos.y <= transform.AbsolutePosition.y + transform.Size.y;
        }
        else
        {
            const float dividerY = transform.AbsolutePosition.y + splitPosition;
            return mousePos.y >= dividerY - (scc.GrabberThickness / 2.0f) &&
                   mousePos.y <= dividerY + (scc.GrabberThickness / 2.0f) &&
                   mousePos.x >= transform.AbsolutePosition.x &&
                   mousePos.x <= transform.AbsolutePosition.x + transform.Size.x;
        }
    }

    SplitContainer* SplitContainer::SetSplitOffset(float offset)
    {
        auto& scc = GetComponent<UISplitContainerComponent>();
        scc.SplitOffset = std::clamp(offset, 0.0f, 1.0f);
        
        MarkLayoutDirty();
        return this;
    }
    
    
    float SplitContainer::GetSplitOffset() const
    {
        auto& scc = GetComponent<UISplitContainerComponent>();
        return scc.SplitOffset;
    }
    
    SplitContainer* SplitContainer::SetMinimumPaneSizes(float first, float second)
    {
        auto& scc = GetComponent<UISplitContainerComponent>();
        
        scc.MinMode = MinimumMode::Pixels;
        scc.FirstMinimum = std::max(0.0f, first);
        scc.SecondMinimum = std::max(0.0f, second);

        MarkLayoutDirty();
        return this;
    }
    
    bool SplitContainer::SetMinimumPaneRatios(float first, float second)
    {
        if (!std::isfinite(first) || !std::isfinite(second) ||
            first < 0.0f || second < 0.0f ||
            first > 1.0f || second > 1.0f ||
            first + second > 1.0f)
        {
            return false;
        }
        auto& scc = GetComponent<UISplitContainerComponent>();

        scc.MinMode = MinimumMode::Ratio;
        scc.FirstMinimum = first;
        scc.SecondMinimum = second;

        MarkLayoutDirty();
        return true;
    }
    
}