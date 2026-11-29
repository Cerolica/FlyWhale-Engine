#include "fwpch.h"
#include "UIWidget.h"
#include "UICanvas.h"

namespace FlyWhale::UI
{

    entt::registry& Widget::Registry() const
    {
        FW_CORE_ASSERT(m_Canvas, "Widget has no associated Canvas!");
        return m_Canvas->GetRegistry();
    }

    Widget::Widget(const std::string& name, Canvas* canvas)
        : m_Canvas(canvas)
    {
        m_Entity = Registry().create();
        AddComponent<UITagComponent>(name);
        AddComponent<UILayoutComponent>();
        AddComponent<UITransformComponent>();
        AddComponent<UIHierarchyComponent>();
        AddComponent<UIWidgetComponent>(UIWidgetComponent{ this });
    }

    Widget::~Widget()
    {
        if (m_Entity != entt::null && m_Canvas)
        {
            Registry().destroy(m_Entity);
        }
    }

    void Widget::AddChild(Ref<Widget> child)
    {
        auto& parentHierarchy = GetComponent<UIHierarchyComponent>();
        auto& childHierarchy = child->GetComponent<UIHierarchyComponent>();
        
        childHierarchy.Parent = m_Entity;

        if (parentHierarchy.FirstChild == entt::null)
        {
            parentHierarchy.FirstChild = child->GetEntity();
        }
        else
        {
            // Find the last sibling and append
            entt::entity current = parentHierarchy.FirstChild;
            while (m_Canvas->GetRegistry().get<UIHierarchyComponent>(current).NextSibling != entt::null)
            {
                current = m_Canvas->GetRegistry().get<UIHierarchyComponent>(current).NextSibling;
            }
            m_Canvas->GetRegistry().get<UIHierarchyComponent>(current).NextSibling = child->GetEntity();
            childHierarchy.PrevSibling = current;
        }

        m_Children.push_back(child);
        child->m_Parent = this;

        MarkLayoutDirty();  
    }

    void Widget::OnEvent(Event& e)
    {
        
    }

    bool Widget::IsPointInside(const Vector2& point) const
    {
        auto& transform = GetComponent<UITransformComponent>();

        return point.x >= transform.GlobalBoundingBox.min.x &&
               point.x <= transform.GlobalBoundingBox.max.x &&
               point.y >= transform.GlobalBoundingBox.min.y &&
               point.y <= transform.GlobalBoundingBox.max.y;
    }

    void Widget::UpdateAnchorOffsets()
    {
        auto& layout = GetComponent<UILayoutComponent>();
        auto& transform = GetComponent<UITransformComponent>();
        const Vector2 parentSize = GetParentSize();

        layout.AnchorOffset.Left   = transform.Position.x - (parentSize.x * layout.AnchorPoint.Left);
        layout.AnchorOffset.Top    = transform.Position.y - (parentSize.y * layout.AnchorPoint.Top);
    
        layout.AnchorOffset.Right  = (transform.Position.x + transform.Size.x) - (parentSize.x * layout.AnchorPoint.Right);
        layout.AnchorOffset.Bottom = (transform.Position.y + transform.Size.y) - (parentSize.y * layout.AnchorPoint.Bottom);
    }

    const std::string& Widget::GetName() const
    {
        auto& tc = GetComponent<UITagComponent>();
        return tc.Name;
    }

    Widget* Widget::SetName(const std::string& name)
    {
        auto& tc = GetComponent<UITagComponent>();
        tc.Name = name;
        return this;
    }

    const Vector2& Widget::GetCustomMinimumSize() const
    {
        auto& layout = GetComponent<UILayoutComponent>();
        return layout.CustomMinimumSize;
    }

    const float Widget::GetCustomMinimumSizeX() const
    {
        auto& layout = GetComponent<UILayoutComponent>();
        return layout.CustomMinimumSize.x;
    }

    const float Widget::GetCustomMinimumSizeY() const
    {
        auto& layout = GetComponent<UILayoutComponent>();
        return layout.CustomMinimumSize.y;
    }

    Widget* Widget::SetCustomMinimumSize(const Vector2& size)
    {
        auto& layout = GetComponent<UILayoutComponent>();
        layout.CustomMinimumSize = size;

        layout.MinimumSizeChanged = true;
        MarkLayoutDirty();
        return this;
    }

    Widget* Widget::SetCustomMinimumSizeX(float sizeX)
    {
        auto& layout = GetComponent<UILayoutComponent>();
        layout.CustomMinimumSize.x = sizeX;

        layout.MinimumSizeChanged = true;
        MarkLayoutDirty();
        return this;
    }

    Widget* Widget::SetCustomMinimumSizeY(float sizeY)
    {
        auto& layout = GetComponent<UILayoutComponent>();
        layout.CustomMinimumSize.y = sizeY;

        layout.MinimumSizeChanged = true;
        MarkLayoutDirty();
        return this;
    }

    const Vector2& Widget::GetCustomMaximumSize() const
    {
        auto& layout = GetComponent<UILayoutComponent>();
        return layout.CustomMaximumSize;
    }

    const float Widget::GetCustomMaximumSizeX() const
    {
        auto& layout = GetComponent<UILayoutComponent>();
        return layout.CustomMaximumSize.x;
    }

    const float Widget::GetCustomMaximumSizeY() const
    {
        auto& layout = GetComponent<UILayoutComponent>();
        return layout.CustomMaximumSize.y;
    }

    Widget* Widget::SetCustomMaximumSize(const Vector2& size)
    {
        auto& layout = GetComponent<UILayoutComponent>();
        layout.CustomMaximumSize = size;

        MarkLayoutDirty();
        return this;
    }

    Widget* Widget::SetCustomMaximumSizeX(float sizeX)
    {
        auto& layout = GetComponent<UILayoutComponent>();
        layout.CustomMaximumSize.x = sizeX;

        MarkLayoutDirty();
        return this;
    }

    Widget* Widget::SetCustomMaximumSizeY(float sizeY)
    {
        auto& layout = GetComponent<UILayoutComponent>();
        layout.CustomMaximumSize.y = sizeY;

        MarkLayoutDirty();
        return this;
    }

    const AnchorPreset Widget::GetAnchor() const
    {
        auto& layout = GetComponent<UILayoutComponent>();
        return layout.AnchorPreset;
    }

    Widget* Widget::SetAnchor(AnchorPreset preset)
    {
        auto& layout = GetComponent<UILayoutComponent>();
        auto& transform = GetComponent<UITransformComponent>();
        Vector2 parentSize = GetParentSize();
        
        layout.AnchorPreset = preset;
        layout.AnchorPoint = AnchorUtils::GetPointForPreset(preset);

        transform.Position.x = (layout.AnchorPoint.Left * parentSize.x) - (transform.Size.x * layout.AnchorPoint.Left);
        transform.Position.y = (layout.AnchorPoint.Top * parentSize.y) - (transform.Size.y * layout.AnchorPoint.Top);

        UpdateAnchorOffsets();
                
        MarkLayoutDirty();

        return this;
    }

    const AnchorPoint Widget::GetAnchorPoint() const
    {
        auto& layout = GetComponent<UILayoutComponent>();
        return layout.AnchorPoint;
    }
    
    Widget* Widget::SetAnchorPoint(const AnchorPoint& point)
    {
        auto& layout = GetComponent<UILayoutComponent>();
        
        layout.AnchorPreset = AnchorPreset::Custom;
        layout.AnchorPoint = point;

        MarkLayoutDirty();

        return this;
    }

    const Vector2& Widget::GetSize() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.Size;
    }

    const float Widget::GetSizeX() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.Size.x;
    }

    const float Widget::GetSizeY() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.Size.y;
    }

    Widget* Widget::SetSize(const Vector2& size)
    {
        auto& layout = GetComponent<UILayoutComponent>();
        auto& transform = GetComponent<UITransformComponent>();

        if (transform.Size == size) return this;

        transform.Size = size;
        
        UpdateAnchorOffsets();

        MarkLayoutDirty();
        return this;
    }

    Widget* Widget::SetSizeX(float x)
    {
        auto& transform = GetComponent<UITransformComponent>();

        if (transform.Size.x == x) return this;

        transform.Size.x = x;

        UpdateAnchorOffsets();

        MarkLayoutDirty();
        return this;
    }

    Widget* Widget::SetSizeY(float y)
    {
        auto& transform = GetComponent<UITransformComponent>();
        
        if (transform.Size.y == y) return this;
        
        transform.Size.y = y;

        UpdateAnchorOffsets();

        MarkLayoutDirty();
        return this;
    }

    const Vector2& Widget::GetParentSize() const
    {
        auto& hierarchy = GetComponent<UIHierarchyComponent>();
        if (hierarchy.Parent != entt::null)
        {
            return Registry().get<UITransformComponent>(hierarchy.Parent).Size;
        }
        // If no parent, the canvas is the parent
        static Vector2 fallbackSize = { 0.0f, 0.0f };
        if (!m_Canvas)
        {
            fallbackSize = { 0.0f, 0.0f };
            return fallbackSize;
        }
        fallbackSize = { (float)m_Canvas->GetCanvasWidth(), (float)m_Canvas->GetCanvasHeight() };
        return fallbackSize;
    }

    const Vector2& Widget::GetPosition() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.Position;
    }

    const float Widget::GetPositionX() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.Position.x;
    }

    const float Widget::GetPositionY() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.Position.y;
    }

    Widget* Widget::SetPosition(const Vector2& position)
    {
        auto& transform = GetComponent<UITransformComponent>();

        if (transform.Position == position) return this;

        transform.Position = position;

        UpdateAnchorOffsets();

        MarkLayoutDirty();
        return this;
    }

    Widget* Widget::SetPositionX(float x)
    {
        auto& transform = GetComponent<UITransformComponent>();
        
        if (transform.Position.x == x) return this;
        
        transform.Position.x = x;

        UpdateAnchorOffsets();

        MarkLayoutDirty();
        return this;
    }

    Widget* Widget::SetPositionY(float y)
    {
        auto& transform = GetComponent<UITransformComponent>();
        
        if (transform.Position.y == y) return this;
        
        transform.Position.y = y;

        UpdateAnchorOffsets();

        MarkLayoutDirty();
        return this;
    }

    const float Widget::GetRotation() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.Rotation;
    }

    Widget* Widget::SetRotation(float rotation)
    {
        auto& transform = GetComponent<UITransformComponent>();
        transform.Rotation = rotation;

        MarkTransformDirty();
        return this;
    }

    const Vector2& Widget::GetScale() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.Scale;
    }

    Widget* Widget::SetScale(const Vector2& scale)
    {
        auto& transform = GetComponent<UITransformComponent>();
        transform.Scale = scale;

        MarkTransformDirty();
        return this;
    }

    const Vector2& Widget::GetGlobalPosition() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.GlobalBoundingBox.min;
    }

    void Widget::MarkLayoutDirty(bool minimumSizeChanged)
    {
        if (m_Canvas)
            m_Canvas->QueueLayoutUpdate(m_Entity, minimumSizeChanged);
    }

    void Widget::MarkTransformDirty()
    {
        auto& transform = GetComponent<UITransformComponent>();
        transform.TransformDirty = true;
    }

}