#pragma once
#include "FlyWhale/UI/Core/UIWidget.h"

namespace FlyWhale::UI
{

    class Panel : public Widget
    {
    public:
        Panel() = default;
        Panel(const std::string& name, Canvas* canvas, 
              const Vector4& color = { 0.015625f, 0.1328125f, 0.2265625f, 1.0f });

        const Vector4& GetColor() const;
        Panel* SetColor(const Vector4& color);
    };
}