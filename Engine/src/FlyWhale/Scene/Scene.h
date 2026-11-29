#pragma once

#include "entt.hpp"

#include "FlyWhale/Core/Timestep.h"
#include "FlyWhale/Renderer/RenderCommandBuffer.h"

namespace FlyWhale
{

    class Entity;
    class Scene
    {
    public:
        Scene();
        ~Scene();

        Entity CreateEntity(const std::string& name = std::string());
        Entity CreateEntityWithUUID(UUID uuid, const std::string& name = std::string());
        Entity GetEntityByUUID(UUID uuid);

        void OnUpdate(Timestep ts);
        void OnRender(const Ref<RenderCommandBuffer>& cmd);
        void OnViewportResize(uint32_t width, uint32_t height);
    private:
        entt::registry m_Registry;
        uint32_t m_ViewportWidth = 0, m_ViewportHeight = 0;

        std::unordered_map<UUID, entt::entity> m_EntityMap;

        friend class Entity;
        friend class SceneSerializer;
        friend class SceneHierarchyPanel;
    };
}