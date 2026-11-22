#include "fwpch.h"
#include "UICanvas.h"

#include "FlyWhale/Renderer/Renderer2D.h"
#include "FlyWhale/Core/Application.h"

namespace FlyWhale::UI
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
            for (entt::entity root : LayoutQueue)
            {
                // Bottom-Up Minimum Size pass
                SystemMinimumSizeUpdate(root);

                // Top-Down Layout pass
                Rect parentConstraintRect = { { 0.0f, 0.0f }, { (float)m_CanvasWidth, (float)m_CanvasHeight } };
                auto& hierarchy = m_Registry.get<UIHierarchyComponent>(root);

                if (hierarchy.Parent != entt::null)
                {
                    Vector2 parentSize = m_Registry.get<UITransformComponent>(hierarchy.Parent).Size;
                    parentConstraintRect = { { 0.0f, 0.0f }, parentSize };
                }

                SystemLayoutUpdate(root, parentConstraintRect);
            }
            LayoutQueue.clear();

            for (entt::entity root : TransformQueue)
            {
                Vector2 parentGlobalPos = {0, 0};
                auto& hierarchy = m_Registry.get<UIHierarchyComponent>(root);
                
                if (hierarchy.Parent != entt::null) {
                    parentGlobalPos = m_Registry.get<UITransformComponent>(hierarchy.Parent).GlobalBoundingBox.min;
                }

                SystemTransformUpdate(root, parentGlobalPos);
            }
            TransformQueue.clear();

            SystemCursorUpdate();
        }


    }

    void Canvas::OnRender()
    {
        Renderer2D::BeginScene(m_UICamera);

        RenderCommand::SetViewport(0, 0, m_CanvasWidth, m_CanvasHeight);
        RenderCommand::SetClearColor({ 0.1f, 0.1f, 0.5f, 1.0f });
        RenderCommand::Clear();
        
        auto renderableView = m_Registry.view<UILayoutComponent, UIRenderDelegateComponent>();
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
        if (!m_RootWidget) return;

        SystemEventDispatcher(e);
    }

    void Canvas::SetRootWidget(Ref<Widget> widget)
    {
        m_RootWidget = widget;
        
        if (m_RootWidget)
        {
            m_RootWidget->SetCustomMinimumSize({ static_cast<float>(m_CanvasWidth), static_cast<float>(m_CanvasHeight) });
        }
    }

    void Canvas::QueueLayoutUpdate(entt::entity entity, bool minimumSizeChanged)
    {
        if (entity == entt::null) return;

        entt::entity current = entity;
        entt::entity highestEntity = entity;

        while (current != entt::null)
        {
            auto& layout = m_Registry.get<UILayoutComponent>(current);

            if (layout.LayoutDirty && (!minimumSizeChanged || layout.MinimumSizeChanged))
                return;

            layout.LayoutDirty = true;
            layout.MinimumSizeChanged = minimumSizeChanged;

            highestEntity = current;

            if (layout.UILayoutMode == LayoutMode::Anchors || layout.ClipContents) 
                break;

            current = m_Registry.get<UIHierarchyComponent>(current).Parent;
        }

        LayoutQueue.push_back(highestEntity);
    }

    void Canvas::QueueTransformUpdate(entt::entity entity)
    {
        auto& transform = m_Registry.get<UITransformComponent>(entity);
        if (transform.TransformDirty) return;

        transform.TransformDirty = true;
        TransformQueue.push_back(entity);
    }

    void Canvas::SystemMinimumSizeUpdate(entt::entity entity)
    {
        auto& hierarchy = m_Registry.get<UIHierarchyComponent>(entity);
        auto& layout = m_Registry.get<UILayoutComponent>(entity);
        auto& transform = m_Registry.get<UITransformComponent>(entity);

        entt::entity child = hierarchy.FirstChild;
        while (child != entt::null)
        {
            SystemMinimumSizeUpdate(child);
            child = m_Registry.get<UIHierarchyComponent>(child).NextSibling;
        }

        if (layout.MinimumSizeChanged)
        {
            // Custom minimum size calculate function(get from UILayoutSystems.h or smth)
            auto* MinSizeSolver = m_Registry.try_get<UIMinimumSizeSolverComponent>(entity);
            if (MinSizeSolver && MinSizeSolver->CalculateMinimumSize)
            {
                layout.CustomMinimumSize = MinSizeSolver->CalculateMinimumSize(m_Registry, entity);
            }

            layout.MinimumSizeChanged = false;
        }
    }

    void Canvas::SystemLayoutUpdate(entt::entity entity, const Rect& localConstraintBox, bool forceUpdate)
    {
        auto& hierarchy = m_Registry.get<UIHierarchyComponent>(entity);
        auto& layout = m_Registry.get<UILayoutComponent>(entity);
        auto& transform = m_Registry.get<UITransformComponent>(entity);

        if (!layout.LayoutDirty && !forceUpdate) return;

        bool sizeChanged = false;

        bool wasDirty = layout.LayoutDirty;

        if (layout.LayoutDirty || forceUpdate)
        {
            // Custom layout calculating logic
            Vector2 oldSize = transform.Size;
            Vector2 constraintSize = localConstraintBox.Size();

            float minX = localConstraintBox.min.x + (constraintSize.x * layout.AnchorPoint.Left) + layout.AnchorOffset.Left;
            float minY = localConstraintBox.min.y + (constraintSize.y * layout.AnchorPoint.Top) + layout.AnchorOffset.Top;
            float maxX = localConstraintBox.min.x + (constraintSize.x * layout.AnchorPoint.Right) + layout.AnchorOffset.Right;
            float maxY = localConstraintBox.min.y + (constraintSize.y * layout.AnchorPoint.Bottom) + layout.AnchorOffset.Bottom;

            transform.Size = { maxX - minX, maxY - minY };

            transform.Size.x = std::max(transform.Size.x, layout.CustomMinimumSize.x);
            transform.Size.y = std::max(transform.Size.y, layout.CustomMinimumSize.y);

            transform.Position = { minX, minY }; // Local position

            if (transform.Size != oldSize) sizeChanged = true;

            QueueTransformUpdate(entity);

            layout.LayoutDirty = false; // Reset flag
        }

        auto* layoutSolver = m_Registry.try_get<UILayoutSolverComponent>(entity);

        bool forceChildren = sizeChanged ||  (wasDirty && layoutSolver != nullptr);

        entt::entity child = hierarchy.FirstChild;
        size_t childIndex = 0;

        // Assume this widget's global box is parentBoundingBox.min + transform.Position. 
        // Pass 3 will make it completely accurate with rotation, but for layout, use strict AABB.
        Rect myLayoutBox = { { 0.0f, 0.0f }, transform.Size };

        while (child != entt::null)
        {
            Rect childConstraintArea = myLayoutBox;
            if (layoutSolver && layoutSolver->CalculateChildArea) 
            {
                childConstraintArea = layoutSolver->CalculateChildArea(m_Registry, entity, childIndex);
            }
            
            SystemLayoutUpdate(child, childConstraintArea, forceChildren);
            
            child = m_Registry.get<UIHierarchyComponent>(child).NextSibling;
            childIndex++;
        }
    }

    void Canvas::SystemTransformUpdate(entt::entity entity, const Vector2& parentGlobalPos)
    {
        auto& hierarchy = m_Registry.get<UIHierarchyComponent>(entity);
        auto& transform = m_Registry.get<UITransformComponent>(entity);

        bool needsUpdate = transform.TransformDirty;
        Vector2 myGlobalPos = transform.GlobalBoundingBox.min;

        if (needsUpdate)
        {
            myGlobalPos = parentGlobalPos + transform.Position;
            
            transform.GlobalBoundingBox.min = myGlobalPos;
            transform.GlobalBoundingBox.max = myGlobalPos + transform.Size;

            transform.TransformDirty = false;
        } 

        // Recurse to children
        entt::entity child = hierarchy.FirstChild;
        while (child != entt::null)
        {
            if (needsUpdate) 
            {
                m_Registry.get<UITransformComponent>(child).TransformDirty = true;
            }
            SystemTransformUpdate(child, myGlobalPos);
            child = m_Registry.get<UIHierarchyComponent>(child).NextSibling;
        }
    }

    void Canvas::SystemRender()
    {

    }

    void Canvas::SystemEventDispatcher(Event& e)
    {
        // UI Focus Pipeline
        if (e.IsInCategory(EventCategoryKeyboard) && m_FocusedWidget != entt::null)
        {
            DispatchEventToWidget(m_FocusedWidget, e);
            if (e.Handled) return;
        }

        // Mouse Capture Pipeline (Dragging Operations)
        if (e.IsInCategory(EventCategoryMouse) && m_CapturedWidget != entt::null)
        {
            DispatchEventToWidget(m_CapturedWidget, e);
            if (e.Handled) return;
        }

        // Normal Spatial Hit-Testing Pipeline (Clicks, Hovers)
        if (e.IsInCategory(EventCategoryMouse))
        {
            Vector2 mousePos = { Input::GetMouseX(), Input::GetMouseY() };
            
            entt::entity target = FindTopmostHoveredWidget(m_RootWidget->GetEntity(), mousePos);
            
            if (target != entt::null)
            {
                DispatchEventToWidget(target, e);
            }
        }
    }

    entt::entity Canvas::FindTopmostHoveredWidget(entt::entity entity, const Vector2& mousePos)
    {
        // Skip hidden widgets
        auto* visibility = m_Registry.try_get<UIVisibilityComponent>(entity);
        if (visibility && !visibility->IsVisible) return entt::null;

        auto& hierarchy = m_Registry.get<UIHierarchyComponent>(entity);

        // 1. Gather all children
        std::vector<entt::entity> children;
        entt::entity child = hierarchy.FirstChild;
        while (child != entt::null)
        {
            children.push_back(child);
            child = m_Registry.get<UIHierarchyComponent>(child).NextSibling;
        }

        // 2. Traverse children in reverse order (Top-most visuals first)
        for (auto it = children.rbegin(); it != children.rend(); ++it)
        {
            entt::entity hit = FindTopmostHoveredWidget(*it, mousePos);
            if (hit != entt::null) 
                return hit; // We found the deepest, topmost child!
        }

        // 3. If no children were hit, check if this widget itself is hit
        auto* transform = m_Registry.try_get<UITransformComponent>(entity);
        if (transform)
        {
            const auto& min = transform->GlobalBoundingBox.min;
            const auto& max = transform->GlobalBoundingBox.max;

            if (mousePos.x >= min.x && mousePos.x <= max.x &&
                mousePos.y >= min.y && mousePos.y <= max.y)
            {
                return entity;
            }
        }

        return entt::null;
    }

    void Canvas::DispatchEventToWidget(entt::entity entity, Event& e)
    {
        if (entity == entt::null || !m_Registry.valid(entity)) return;

        // Bridge from ECS back to the C++ instance to call OnEvent
        auto* wc = m_Registry.try_get<UIWidgetComponent>(entity);
        if (wc && wc->Instance)
        {
            wc->Instance->OnEvent(e);
        }
    }

    void Canvas::SystemCursorUpdate()
    {
        const Vector2 mousePos = { Input::GetMouseX(), Input::GetMouseY() };
        CursorType desiredCursor = CursorType::Arrow;

        // 1. If a widget has captured the mouse (like dragging a slider), it gets absolute priority
        if (m_CapturedWidget != entt::null)
        {
            auto* wc = m_Registry.try_get<UIWidgetComponent>(m_CapturedWidget);
            if (wc && wc->Instance)
            {
                desiredCursor = wc->Instance->GetCursorStyle(mousePos);
            }
        }
        // 2. Otherwise, ask the widget currently under the mouse
        else if (m_RootWidget)
        {
            entt::entity hovered = FindTopmostHoveredWidget(m_RootWidget->GetEntity(), mousePos);
            if (hovered != entt::null)
            {
                auto* wc = m_Registry.try_get<UIWidgetComponent>(hovered);
                if (wc && wc->Instance)
                {
                    desiredCursor = wc->Instance->GetCursorStyle(mousePos);
                }
            }
        }

        // 3. Only tell the OS to change the cursor if it actually changed
        if (m_CurrentCursor != desiredCursor)
        {
            m_CurrentCursor = desiredCursor;
            Application::Get().GetWindow().SetCursor(m_CurrentCursor);
        }
    }

}