#include "fwpch.h"
#include "UIViewport.h"
#include "FlyWhale/UI/Systems/UIRenderSystems.h"


namespace FlyWhale::UI
{

    Viewport::Viewport(const std::string& name, Canvas* canvas, Ref<Framebuffer> framebuffer)
        : Widget(name, canvas)
    {
        AddComponent<UIViewportComponent>(framebuffer);
        AddComponent<UIRenderDelegateComponent>(UIRenderDelegateComponent{ &RenderSystem::DrawViewport });
    }
}