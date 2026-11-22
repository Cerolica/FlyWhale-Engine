#pragma once
#include "UIContainer.h"

namespace FlyWhale::UI
{

    class SplitContainer : public Container
    {
    public:
        SplitContainer() = default;
        SplitContainer(const std::string& name, Canvas* canvas);

        virtual void OnEvent(Event& e) override;
        virtual CursorType GetCursorStyle(const Vector2& mousePos) const override;

        bool IsResizeable();
        SplitContainer* SetResizeable(bool isResizable);

        bool IsVertical();
        SplitContainer* SetVertical(bool isVertical);

        SplitContainer* SetSplitOffset(float offset);
        float GetSplitOffset() const;

        float GetGrabberThickness() const;
        SplitContainer* SetGrabberThickness(float grabberThickness);

        SplitContainer* SetMinimumPaneSizes(float first, float second);
        bool SetMinimumPaneRatios(float first, float second);
        float GetFirstMinimumPaneSize() const;
        float GetSecondMinimumPaneSize() const;

    private:
        float GetSplitPosition() const;
        bool IsMouseOverGrabber(const Vector2& mousePos) const;
    };
}