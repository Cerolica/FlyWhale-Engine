#pragma once

#include "UIWidget.h"

#include "FlyWhale/Core/Timestep.h"
#include "FlyWhale/Events/Event.h"

#include "FlyWhale/Renderer/Editor2DCamera.h"
#include "FlyWhale/Renderer/RenderCommand.h"

#include <entt.hpp>

namespace FlyWhale::UI2
{

    class Widget;
    struct Rect;

    class Canvas
    {
    public:
        Canvas() = default;
        Canvas(uint32_t width, uint32_t height);
        virtual ~Canvas() = default;

        void SetRootWidget(Ref<Widget> widget);

        void OnResize(uint32_t width, uint32_t height);
        void OnUpdate(Timestep ts);
        void OnRender();
        void OnEvent(Event& e);

        entt::registry& GetRegistry() { return m_Registry; }

        uint32_t GetCanvasWidth() const { return m_CanvasWidth; }
        uint32_t GetCanvasHeight() const { return m_CanvasHeight; }

    private:
        void SystemLayoutUpdate(entt::entity entity, const Rect& parentRect, const Matrix4& parentTransform);
        void SystemRender();
        void SystemEventDispatcher(Event& e);

    private:
        entt::registry m_Registry;

        Ref<Widget> m_RootWidget;
        Editor2DCamera m_UICamera;

        uint32_t m_CanvasWidth, m_CanvasHeight;
    };
}