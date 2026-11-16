#include "fwpch.h"
#include "UIViewport.h"
#include "FlyWhale/UI2/Systems/UIRenderSystems.h"


namespace FlyWhale::UI2
{

    Viewport::Viewport(const std::string& name, Canvas* canvas, Ref<Framebuffer> framebuffer)
        : Widget(name, canvas)
    {
        AddComponent<UIViewportComponent>(framebuffer);
        AddComponent<UIRenderDelegateComponent>(UIRenderDelegateComponent{ &RenderSystem::DrawViewport });
    }
}