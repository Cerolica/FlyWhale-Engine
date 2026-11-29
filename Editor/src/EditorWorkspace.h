#pragma once
#include <FlyWhale.h>

namespace FlyWhale
{
    struct EditorContext
    {
        Ref<Scene> ActiveScene;
        Entity SelectedEntity;
    };

    class EditorWorkspace
    {
    public:
        //EditorWorkspace() = default;
        void Build(EditorContext& context, 
                   const Ref<Framebuffer>& sceneFramebuffer,
                   uint32_t width,
                   uint32_t height);
        void OnResize(uint32_t width, uint32_t height);
        void OnUpdate(Timestep ts);
        void OnRender(const Ref<RenderCommandBuffer>& cmd);
        void OnEvent(Event& e);

        Vector2 GetViewportSize() const
        {
            return m_Viewport ? m_Viewport->GetSize() : Vector2{ 0.0f, 0.0f };
        }

        Vector2 GetViewportPosition() const
        {
            if (!m_Viewport || !m_Canvas)
                return { 0.0f, 0.0f };

            const auto& transform = m_Canvas->GetRegistry().get<UI::UITransformComponent>(m_Viewport->GetEntity());
            return transform.GlobalBoundingBox.min;
        }
    private:
        EditorContext* m_Context = nullptr;
        Ref<UI::Canvas> m_Canvas;
        Ref<UI::Viewport> m_Viewport;
    };
}