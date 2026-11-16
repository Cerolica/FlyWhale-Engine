#pragma once
#include "FlyWhale/UI2/Core/UIWidget.h"

namespace FlyWhale::UI2
{

    class Viewport : public Widget
    {
    public:
        Viewport() = default;
        Viewport(const std::string& name, Canvas* canvas, Ref<Framebuffer> framebuffer);
    };
}