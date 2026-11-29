#include "fwpch.h"
#include "Scene.h"

#include "Components.h"

#include "FlyWhale/Math/Math.h"
#include "FlyWhale/Renderer/Renderer2D.h"
#include "FlyWhale/Asset/AssetManager.h"

#include "Entity.h"

namespace FlyWhale
{
    Scene::Scene()
    {
    }

    Scene::~Scene()
    {

    }

    Entity Scene::CreateEntity(const std::string& name)
    {
        return CreateEntityWithUUID(UUID(), name);
    }

    Entity Scene::CreateEntityWithUUID(UUID uuid, const std::string& name)
    {

        Entity entity = { m_Registry.create(), this };
        entity.AddComponent<IDComponent>(uuid);
        entity.AddComponent<TransformComponent>();
        auto& tag = entity.AddComponent<TagComponent>();
        tag.Tag = name.empty() ? "Entity" : name;

        m_EntityMap[uuid] = entity.GetEntityHandle();
        return entity;
    }

    Entity Scene::GetEntityByUUID(UUID uuid)
    {
        auto it = m_EntityMap.find(uuid);
        if (it != m_EntityMap.end())
            return { it->second, this };
        return {};
    }

    void Scene::OnUpdate(Timestep ts)
    {

        // Update scripts
        // --------------
        {
            m_Registry.view<NativeScriptComponent>().each([=](auto entity, auto& nsc)
            {
                if (!nsc.Instance)
                {
                    nsc.Instance = nsc.InstantiateScript();
                    nsc.Instance->m_Entity = Entity{ entity, this };
                    nsc.Instance->OnCreate();
                }

                nsc.Instance->OnUpdate(ts);
            });  
        }        
    }

    void Scene::OnRender(const Ref<RenderCommandBuffer>& cmd)
    {
        // Render 2D
        // ---------
        Camera* mainCamera = nullptr;
        Matrix4 cameraTransform;
        {
            auto view = m_Registry.view<TransformComponent, CameraComponent>();
            for (auto entity : view)
            {
                auto [transform, camera] = view.get<TransformComponent, CameraComponent>(entity);

                if (camera.Primary)
                {
                    mainCamera = &camera.Camera;
                    cameraTransform = transform.GetTransform();
                    break;
                }
            }
        }

        if (!mainCamera)
            return;

        
        Renderer2D::BeginScene(cmd, mainCamera->GetProjection(), cameraTransform);

        auto group = m_Registry.group<TransformComponent>(entt::get<SpriteRendererComponent>);

        for (auto entity : group)
        {
            auto [transform, sprite] = group.get<TransformComponent, SpriteRendererComponent>(entity);

            if (sprite.Texture != UUID(0))
            {
                Ref<Texture2D> texture = AssetManager::GetAsset<Texture2D>(sprite.Texture);
                if (texture)
                    Renderer2D::DrawQuad(transform.GetTransform(), texture, sprite.TilingFactor, sprite.Color);
            }
            else
            {
                Renderer2D::DrawQuad(transform.GetTransform(), sprite.Color);
            }
        }

        Renderer2D::EndScene();
        
    }

    void Scene::OnViewportResize(uint32_t width, uint32_t height)
    {
        m_ViewportWidth = width;
        m_ViewportHeight = height;

        auto view = m_Registry.view<CameraComponent>();
        for (auto entity : view)
        {
            auto& cameraComponent = view.get<CameraComponent>(entity);
            if (!cameraComponent.FixedAspectRatio)
                cameraComponent.Camera.SetViewportSize(width, height);
        }
    }


}