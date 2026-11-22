#pragma once
#include "FlyWhale/UI/Core/UIWidget.h"

namespace FlyWhale::UI
{

    class Viewport : public Widget
    {
    public:
        Viewport() = default;
        Viewport(const std::string& name, Canvas* canvas, Ref<Framebuffer> framebuffer);
    };
}