#pragma once

#include "UIWidget.h"

#include "FlyWhale/Core/Timestep.h"
#include "FlyWhale/Events/Event.h"

#include "FlyWhale/Renderer/Editor2DCamera.h"
#include "FlyWhale/Renderer/RenderCommandBuffer.h"

#include <entt.hpp>

namespace FlyWhale::UI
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
        void OnRender(const Ref<RenderCommandBuffer>& commandBuffer);
        void OnEvent(Event& e);

        entt::registry& GetRegistry() { return m_Registry; }

        uint32_t GetCanvasWidth() const { return m_CanvasWidth; }
        uint32_t GetCanvasHeight() const { return m_CanvasHeight; }

        void QueueLayoutUpdate(entt::entity entity, bool minimumSizeChanged);

        void SetCapturedWidget(entt::entity entity) { m_CapturedWidget = entity; }
        void ReleaseCapturedWidget() { m_CapturedWidget = entt::null; }
        entt::entity GetCapturedWidget() const { return m_CapturedWidget; }

        // --- UI Focus (Persistent keyboard states) ---
        void SetFocusedWidget(entt::entity entity) { m_FocusedWidget = entity; }
        void ReleaseFocusedWidget() { m_FocusedWidget = entt::null; }
        entt::entity GetFocusedWidget() const { return m_FocusedWidget; }

    private:
        // 3 pass system for ui
        // --------------------

        // Pass 1
        // Recalculate minimum size for every widget that is marked MinimumSizeChanged
        // and use extra calculating logic for custom widget
        // using bottom-up pass
        void SystemMinimumSizeUpdate(entt::entity entity);
        // Pass 2
        // Recalulate layout for itself and then calculate the child node
        // using top-down pass
        void SystemLayoutUpdate(entt::entity entity, const Rect& localConstraintBox, bool forceUpdate = false);
        void SystemTransformUpdate(entt::entity entity, const Vector2& parentGlobalPos, Rect currentClipRect, int depth);
        // --------------------
        void SystemRender();
        void SystemEventDispatcher(Event& e);

        void SystemCursorUpdate();

        entt::entity FindTopmostHoveredWidget(entt::entity entity, const Vector2& mousePos);
        void DispatchEventToWidget(entt::entity entity, Event& e);

    private:
        entt::registry m_Registry;

        entt::entity m_CapturedWidget = entt::null;
        entt::entity m_FocusedWidget = entt::null;

        CursorType m_CurrentCursor = CursorType::Arrow;

        Ref<Widget> m_RootWidget = nullptr;
        Editor2DCamera m_UICamera;

        Ref<RenderPass> m_UIRenderPass = nullptr;

        std::vector<entt::entity> m_LayoutQueue;

        std::vector<entt::entity> m_RenderQueue;

        uint32_t m_CanvasWidth, m_CanvasHeight;
    };
}