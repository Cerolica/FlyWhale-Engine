#include "fwpch.h"
#include "UIWidget.h"
#include "UICanvas.h"

namespace FlyWhale::UI2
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
        AddComponent<UITransformComponent>();
        AddComponent<UIHierarchyComponent>();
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
        if (e.IsInCategory(EventCategoryMouse))
        {
            for (auto it = m_Children.rbegin(); it != m_Children.rend(); ++it)
            {
                auto& child = *it;

                const Vector2 mousePos = { Input::GetMouseX(), Input::GetMouseY() };
                
                if (!child->IsPointInside(mousePos)) continue;

                child->OnEvent(e);

                if (e.Handled) return;
            }
        }
    }

    bool Widget::IsPointInside(const Vector2& point) const
    {
        auto& transform = GetComponent<UITransformComponent>();

        return point.x >= transform.AbsolutePosition.x &&
               point.x <= transform.AbsolutePosition.x + transform.Size.x &&
               point.y >= transform.AbsolutePosition.y &&
               point.y <= transform.AbsolutePosition.y + transform.Size.y;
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


    const AnchorPreset Widget::GetAnchor() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.AnchorPreset;
    }

    Widget* Widget::SetAnchor(AnchorPreset preset)
    {
        auto& transform = GetComponent<UITransformComponent>();
        
        transform.AnchorPreset = preset;
        transform.AnchorPoint = AnchorUtils::GetPointForPreset(preset);
                
        MarkLayoutDirty();

        return this;
    }

    const AnchorPoint Widget::GetAnchorPoint() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.AnchorPoint;
    }
    
    Widget* Widget::SetAnchorPoint(const AnchorPoint& point)
    {
        auto& transform = GetComponent<UITransformComponent>();
        
        transform.AnchorPreset = AnchorPreset::Custom;
        transform.AnchorPoint = point;

        MarkLayoutDirty();

        return this;
    }


    const Rect& Widget::GetRect() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.LayoutRect;
    }

    Widget* Widget::SetRect(const Rect& rect)
    {
        auto& transform = GetComponent<UITransformComponent>();
        transform.LayoutRect = rect;

        MarkLayoutDirty();

        return this;
    }

    Widget* Widget::SetRectMax(const Vector2& max)
    {
        auto& transform = GetComponent<UITransformComponent>();
        transform.LayoutRect.max = max;

        MarkLayoutDirty();
        
        return this;
    }

    Widget* Widget::SetRectMin(const Vector2& min)
    {
        auto& transform = GetComponent<UITransformComponent>();
        transform.LayoutRect.min = min;

        MarkLayoutDirty();
        
        return this;
    }


    const Vector2& Widget::GetPosition() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.LocalPosition;
    }

    Widget* Widget::SetPosition(const Vector2& position)
    {
        auto& transform = GetComponent<UITransformComponent>();
        transform.LocalPosition = position;

        MarkLayoutDirty();

        return this;
    }


    const Vector2& Widget::GetSize() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.Size;
    }

    Widget* Widget::SetSize(const Vector2& size)
    {
        auto& transform = GetComponent<UITransformComponent>();
        transform.Size = size;

        MarkLayoutDirty();

        return this;
    }

    Widget* Widget::SetSizeX(float x)
    {
        auto& transform = GetComponent<UITransformComponent>();
        transform.Size.x = x;

        MarkLayoutDirty();

        return this;
    }

    Widget* Widget::SetSizeY(float y)
    {
        auto& transform = GetComponent<UITransformComponent>();
        transform.Size.y = y;

        MarkTransformDirty();

        return this;
    }


    const Vector2& Widget::GetAbsolutePosition() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.AbsolutePosition;
    }


    const Vector2& Widget::GetMiniumSize() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.MinSize;
    }

    const float Widget::GetMiniumSizeX() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.MinSize.x;
    }

    const float Widget::GetMiniumSizeY() const
    {
        auto& transform = GetComponent<UITransformComponent>();
        return transform.MinSize.y;
    }

    Widget* Widget::SetMiniumSize(const Vector2& size)
    {
        auto& transform = GetComponent<UITransformComponent>();
        transform.MinSize = size;

        MarkLayoutDirty();

        return this;
    }

    Widget* Widget::SetMiniumSizeX(float sizeX)
    {
        auto& transform = GetComponent<UITransformComponent>();
        transform.MinSize.x = sizeX;

        MarkLayoutDirty();

        return this;
    }

    Widget* Widget::SetMiniumSizeY(float sizeY)
    {
        auto& transform = GetComponent<UITransformComponent>();
        transform.MinSize.y = sizeY;

        MarkLayoutDirty();

        return this;
    }


    void Widget::MarkLayoutDirty()
    {
        GetComponent<UITransformComponent>().LayoutDirty = true;
        GetComponent<UITransformComponent>().TransformDirty = true;
        
        if (m_Parent)
        {
            m_Parent->MarkLayoutDirty();
        }
    }

    void Widget::MarkTransformDirty()
    {
        GetComponent<UITransformComponent>().TransformDirty = true;
        
        if (m_Parent)
        {
            m_Parent->MarkTransformDirty();
        }
    }

}