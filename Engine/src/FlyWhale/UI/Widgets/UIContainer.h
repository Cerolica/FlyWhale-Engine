#pragma once
#include "FlyWhale/UI/Core/UIWidget.h"

namespace FlyWhale::UI
{

    class Container : public Widget
    {
    public:
        Container() = default;
        Container(const std::string& name, Canvas* canvas)
            : Widget(name, canvas) {}
    };
}