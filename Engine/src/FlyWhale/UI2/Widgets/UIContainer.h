#pragma once
#include "FlyWhale/UI2/Core/UIWidget.h"

namespace FlyWhale::UI2
{

    class Container : public Widget
    {
    public:
        Container() = default;
        Container(const std::string& name, Canvas* canvas)
            : Widget(name, canvas) {}
    };
}