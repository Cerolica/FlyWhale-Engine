#include "fwpch.h"
#include "UICanvas.h"

#include "FlyWhale/Renderer/RendererUI.h"
#include "FlyWhale/Core/Application.h"
#include "FlyWhale/Renderer/Renderer.h"

namespace FlyWhale::UI
{

    Canvas::Canvas(uint32_t width, uint32_t height)
        : m_UICamera(0.0f, static_cast<float>(width), static_cast<float>(height), 0.0f),
          m_CanvasWidth(width), m_CanvasHeight(height) 
    {
        RenderPassSpecification uiPassSpec;
        uiPassSpec.TargetFramebuffer = nullptr;// Default swapchain backbuffer
        uiPassSpec.ColorLoadOp       = AttachmentLoadOp::Clear;
        uiPassSpec.ClearColor        = { 0.08f, 0.09f, 0.11f, 1.0f };
        uiPassSpec.DepthLoadOp       = AttachmentLoadOp::DontCare; // UI doesn't need depth
        m_UIRenderPass = RenderPass::Create(uiPassSpec);
    }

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
            for (entt::entity root : m_LayoutQueue)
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
            m_LayoutQueue.clear();

            m_RenderQueue.clear();

        
            Vector2 rootGlobalPos = {0, 0};
            Rect rootClippingRect = { { 0.0f, 0.0f }, { m_CanvasWidth, m_CanvasHeight } };

            SystemTransformUpdate(m_RootWidget->GetEntity(), rootGlobalPos, rootClippingRect, 0);
            SystemCursorUpdate();
        }


    }

    void Canvas::OnRender(const Ref<RenderCommandBuffer>& commandBuffer)
    {
        commandBuffer->BeginRenderPass(m_UIRenderPass);
        commandBuffer->SetViewport(0, 0, m_CanvasWidth, m_CanvasHeight);

        RendererUI::BeginScene(commandBuffer, m_UICamera.GetViewProjectionMatrix());

        Rect previousClip = { {-1, -1}, {-1, -1} };

        for (entt::entity entity : m_RenderQueue)
        {
            auto& transform = m_Registry.get<UITransformComponent>(entity);
            if (transform.GlobalClipRect.min != previousClip.min || 
                transform.GlobalClipRect.max != previousClip.max)
            {
                RendererUI::Flush();
                int glX = (int)transform.GlobalClipRect.min.x;
                int glY = (int)transform.GlobalClipRect.min.y;
                int glWidth = (int)(transform.GlobalClipRect.max.x - transform.GlobalClipRect.min.x);
                int glHeight = (int)(transform.GlobalClipRect.max.y - transform.GlobalClipRect.min.y);
                commandBuffer->SetScissor(glX, glY, glWidth, glHeight);
                previousClip = transform.GlobalClipRect;
            }

            // 2. Draw
            if (auto* delegate = m_Registry.try_get<UIRenderDelegateComponent>(entity))
            {
                if (delegate && delegate->Draw) delegate->Draw(m_Registry, entity);
            }
        }

        RendererUI::EndScene();
        commandBuffer->EndRenderPass();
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

        m_LayoutQueue.push_back(highestEntity);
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
            Vector2 oldPosition = transform.Position;
            Vector2 constraintSize = localConstraintBox.Size();

            float minX = localConstraintBox.min.x + (constraintSize.x * layout.AnchorPoint.Left) + layout.AnchorOffset.Left;
            float minY = localConstraintBox.min.y + (constraintSize.y * layout.AnchorPoint.Top) + layout.AnchorOffset.Top;
            float maxX = localConstraintBox.min.x + (constraintSize.x * layout.AnchorPoint.Right) + layout.AnchorOffset.Right;
            float maxY = localConstraintBox.min.y + (constraintSize.y * layout.AnchorPoint.Bottom) + layout.AnchorOffset.Bottom;

            transform.Size = { maxX - minX, maxY - minY };

            transform.Size.x = std::max(transform.Size.x, layout.CustomMinimumSize.x);
            transform.Size.y = std::max(transform.Size.y, layout.CustomMinimumSize.y);

            transform.Position = { minX, minY }; // Local position

            if (transform.Position != oldPosition || transform.Size != oldSize)
                transform.TransformDirty = true;
                
            if (transform.Size != oldSize) sizeChanged = true;

            layout.LayoutDirty = false; // Reset flag
        }

        auto* layoutSolver = m_Registry.try_get<UILayoutSolverComponent>(entity);

        bool forceChildren = sizeChanged || (wasDirty && layoutSolver != nullptr);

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

    void Canvas::SystemTransformUpdate(entt::entity entity, const Vector2& parentGlobalPos, Rect currentClipRect, int depth)
    {
        auto& hierarchy = m_Registry.get<UIHierarchyComponent>(entity);
        auto& layout = m_Registry.get<UILayoutComponent>(entity);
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

        Rect visibleRect;
        visibleRect.min.x = std::max(currentClipRect.min.x, transform.GlobalBoundingBox.min.x);
        visibleRect.min.y = std::max(currentClipRect.min.y, transform.GlobalBoundingBox.min.y);
        visibleRect.max.x = std::min(currentClipRect.max.x, transform.GlobalBoundingBox.max.x);
        visibleRect.max.y = std::min(currentClipRect.max.y, transform.GlobalBoundingBox.max.y);

        // Culling check
        // -------------
        if (visibleRect.min.x >= visibleRect.max.x || visibleRect.min.y >= visibleRect.max.y)
        {
            return; 
        }

        Rect nextClipRect = layout.ClipContents ? visibleRect : currentClipRect;

        transform.GlobalClipRect = nextClipRect;
        transform.Depth = depth;

        m_RenderQueue.push_back(entity);

        // Recurse to children
        entt::entity child = hierarchy.FirstChild;
        while (child != entt::null)
        {
            if (needsUpdate) 
            {
                m_Registry.get<UITransformComponent>(child).TransformDirty = true;
            }
            SystemTransformUpdate(child, myGlobalPos, nextClipRect, depth + 1);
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

        auto* transform = m_Registry.try_get<UITransformComponent>(entity);
        if (!transform) return entt::null;

        const auto& clipMin = transform->GlobalClipRect.min;
        const auto& clipMax = transform->GlobalClipRect.max;

        if (mousePos.x < clipMin.x || mousePos.x > clipMax.x ||
            mousePos.y < clipMin.y || mousePos.y > clipMax.y)
        {
            return entt::null; // Masked out by a parent, ignore!
        }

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

        const auto& min = transform->GlobalBoundingBox.min;
        const auto& max = transform->GlobalBoundingBox.max;

        if (mousePos.x >= min.x && mousePos.x <= max.x &&
            mousePos.y >= min.y && mousePos.y <= max.y)
        {
            return entity;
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