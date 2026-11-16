#include "fwpch.h"
#include "UICanvas.h"

#include "FlyWhale/Renderer/Renderer2D.h"

namespace FlyWhale::UI2
{

    Canvas::Canvas(uint32_t width, uint32_t height)
        : m_UICamera(0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f),
          m_CanvasWidth(width), m_CanvasHeight(height) {}

    void Canvas::OnResize(uint32_t width, uint32_t height)
    {
        FW_CORE_WARN("Canvas Resize: {0}, {1}", width, height);

        m_CanvasWidth = width;
        m_CanvasHeight = height;

        m_UICamera.SetProjection(0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f);
        //m_RootWidget.SetMiniumSize({ width, height});
        m_RootWidget->SetSize({width, height});
    }

    void Canvas::OnUpdate(Timestep ts)
    {
        if (m_RootWidget)
        {
            Rect rootRect = { {0, 0}, { (float)m_CanvasWidth, (float)m_CanvasHeight } };
            SystemLayoutUpdate(m_RootWidget->GetEntity(), rootRect, Matrix4(1.0f));
        }
    }

    void Canvas::OnRender()
    {
        Renderer2D::BeginScene(m_UICamera);

        RenderCommand::SetViewport(0, 0, m_CanvasWidth, m_CanvasHeight);
        RenderCommand::SetClearColor({ 0.1f, 0.1f, 0.5f, 1.0f });
        RenderCommand::Clear();
        
        auto renderableView = m_Registry.view<UITransformComponent, UIRenderDelegateComponent>();
        for (auto entity : renderableView)
        {
            const auto& delegate = m_Registry.get<UIRenderDelegateComponent>(entity);

            if (delegate.Draw)
            {
                delegate.Draw(m_Registry, entity);
            }
        }

        Renderer2D::EndScene();
    }

    void Canvas::OnEvent(Event& e)
    {
        m_RootWidget->OnEvent(e);
    }

    void Canvas::SetRootWidget(Ref<Widget> widget)
    {
        m_RootWidget = widget;
        
        if (m_RootWidget)
        {
            m_RootWidget->SetMiniumSize({ static_cast<float>(m_CanvasWidth), static_cast<float>(m_CanvasHeight) });
        }
    }

    void Canvas::SystemLayoutUpdate(entt::entity entity, const Rect& parentRect, const Matrix4& parentTransform)
    {
        auto& transform = m_Registry.get<UITransformComponent>(entity);

        if (transform.LayoutDirty)
        {
            const Vector2 parentSize = parentRect.Size();

            transform.LayoutRect;
            
            transform.LayoutRect.min.x = parentRect.min.x + parentSize.x * transform.AnchorPoint.Left + transform.AnchorOffset.Left;
            transform.LayoutRect.min.y = parentRect.min.y + parentSize.y * transform.AnchorPoint.Top + transform.AnchorOffset.Top;
            transform.LayoutRect.max.x = parentRect.min.x + parentSize.x * transform.AnchorPoint.Right + transform.AnchorOffset.Right;
            transform.LayoutRect.max.y = parentRect.min.y + parentSize.y * transform.AnchorPoint.Bottom + transform.AnchorOffset.Bottom;

            transform.Size = transform.LayoutRect.Size();
            transform.AbsolutePosition = transform.LayoutRect.min;
        }

        auto& hierarchy = m_Registry.get<UIHierarchyComponent>(entity);
        entt::entity currentChild = hierarchy.FirstChild;
        size_t childIndex = 0;

        auto* layoutSolver = m_Registry.try_get<UILayoutSolverComponent>(entity);

        while (currentChild != entt::null)
        {
            Rect childConstraintArea = transform.LayoutRect;

            if (layoutSolver && layoutSolver->CalculateChildArea)
            {
                childConstraintArea = layoutSolver->CalculateChildArea(m_Registry, entity, childIndex);
            }
            
            SystemLayoutUpdate(currentChild, childConstraintArea, Matrix4(1.0f));

            currentChild = m_Registry.get<UIHierarchyComponent>(currentChild).NextSibling;
            childIndex++;
        }
    }

    void Canvas::SystemRender()
    {

    }

    void Canvas::SystemEventDispatcher(Event& e)
    {

    }

}