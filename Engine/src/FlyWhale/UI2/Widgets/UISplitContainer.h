#pragma once
#include "UIContainer.h"

namespace FlyWhale::UI2
{

    class SplitContainer : public Container
    {
    public:
        SplitContainer() = default;
        SplitContainer(const std::string& name, Canvas* canvas);

        virtual void OnEvent(Event& e) override;

        SplitContainer* SetSplitOffset(float offset);
        float GetSplitOffset() const;

        SplitContainer* SetMinimumPaneSizes(float first, float second);
        bool SetMinimumPaneRatios(float first, float second);
    private:
        float GetSplitPosition() const;
        bool IsMouseOverGrabber(const Vector2& mousePos) const;
    };
}