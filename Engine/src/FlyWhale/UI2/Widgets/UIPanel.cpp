#include "fwpch.h"
#include "UIPanel.h"
#include "FlyWhale/UI2/Systems/UIRenderSystems.h"

namespace FlyWhale::UI2
{

    Panel::Panel(const std::string& name, Canvas* canvas, 
                 const Vector4& color) 
        : Widget(name, canvas)
    {
        AddComponent<UIPanelComponent>(color);
        AddComponent<UIRenderDelegateComponent>(UIRenderDelegateComponent{ &RenderSystem::DrawPanel });
    }

    const Vector4& Panel::GetColor() const
    {
        auto& cc = GetComponent<UIPanelComponent>();
        return cc.Color;
    }

    Panel* Panel::SetColor(const Vector4& color)
    {
        auto& cc = GetComponent<UIPanelComponent>();
        cc.Color = color;

        MarkTransformDirty();
        return this;
    }
}