#pragma once

#include "FlyWhale/Core/Core.h"
#include "FlyWhale/Core/Input.h"
#include "FlyWhale/Core/CursorType.h"
#include "FlyWhale/Events/Event.h"
#include "FlyWhale/Events/MouseEvent.h"

#include "UIComponents.h"

namespace FlyWhale::UI
{


    class Canvas;

    class Widget
    {
    public:
        Widget() = default;
        Widget(const std::string& name, Canvas* canvas);

        virtual ~Widget();

        Widget(const Widget&) = delete;

        void AddChild(Ref<Widget> child);

        virtual void OnEvent(Event& e);

        const std::string& GetName() const;
        Widget* SetName(const std::string& name);

        // Layout
        // ------
        
        const Vector2& GetCustomMinimumSize() const;
        const float GetCustomMinimumSizeX() const;
        const float GetCustomMinimumSizeY() const;
        Widget* SetCustomMinimumSize(const Vector2& size);
        Widget* SetCustomMinimumSizeX(float sizeX);
        Widget* SetCustomMinimumSizeY(float sizeY);

        const Vector2& GetCustomMaximumSize() const;
        const float GetCustomMaximumSizeX() const;
        const float GetCustomMaximumSizeY() const;
        Widget* SetCustomMaximumSize(const Vector2& size);
        Widget* SetCustomMaximumSizeX(float sizeX);
        Widget* SetCustomMaximumSizeY(float sizeY);

        const AnchorPreset GetAnchor() const;
        Widget* SetAnchor(AnchorPreset preset);
        
        const AnchorPoint GetAnchorPoint() const;
        Widget* SetAnchorPoint(const AnchorPoint& point);

        //const Rect& GetRect() const;
        //Widget* SetRect(const Rect& rect);
        //Widget* SetRectMax(const Vector2& max);
        //Widget* SetRectMin(const Vector2& min);

        // Transform
        // ---------

        const Vector2& GetSize() const;
        const float GetSizeX() const;
        const float GetSizeY() const;
        Widget* SetSize(const Vector2& size);
        Widget* SetSizeX(float x);
        Widget* SetSizeY(float y);

        const Vector2& GetPosition() const;
        const float GetPositionX() const;
        const float GetPositionY() const;
        Widget* SetPosition(const Vector2& position);
        Widget* SetPositionX(float x);
        Widget* SetPositionY(float y);

        const float GetRotation() const;
        Widget* SetRotation(float rotation);

        const Vector2& GetScale() const;
        Widget* SetScale(const Vector2& scale);

        const Vector2& GetGlobalPosition() const;
        // Idk I don't want to do this
        //Widget* SetGlobalPosition(const Vector2& position) const;

        void MarkLayoutDirty(bool minimumSizeChanged = false);
        void MarkTransformDirty();

        entt::entity GetEntity() const { return m_Entity; }
        virtual CursorType GetCursorStyle(const Vector2& mousePos) const { return CursorType::Arrow; }

        operator bool() const { return m_Entity != entt::null; }
        operator uint32_t() const { return (uint32_t)m_Entity; }
        operator entt::entity() const { return m_Entity; }
        bool operator==(const Widget& other) const 
        { 
            return m_Entity == other.m_Entity 
                 & m_Canvas == other.m_Canvas;
        }

        bool operator!=(const Widget& other) const
        {
            return !(*this == other);
        }
    protected:
        entt::entity m_Entity = entt::null;
        Canvas* m_Canvas = nullptr;

        Widget* m_Parent = nullptr;
        std::vector<Ref<Widget>> m_Children;

        friend class Canvas;
    private:
        entt::registry& Registry() const;
    protected:
        bool IsPointInside(const Vector2& point) const;
    protected:
        const Vector2& GetParentSize() const;
        void UpdateAnchorOffsets();

        template<typename T, typename... Args>
        T& AddComponent(Args&&... args)
        {
            return Registry().emplace<T>(m_Entity, std::forward<Args>(args)...);
        }

        template<typename T>
        T& GetComponent()
        {
            return Registry().get<T>(m_Entity);
        }

        template<typename T>
        T& GetComponent() const
        {
            return Registry().get<T>(m_Entity);
        }

        template<typename T>
        bool HasComponent() const
        {
            return Registry().all_of<T>(m_Entity);
        }

        template<typename T>
        void RemoveComponent()
        {
            FW_CORE_ASSERT(HasComponent<T>(), "Entity does not have component!");

            Registry().remove<T>(m_Entity);
        }

    
    };
    
}