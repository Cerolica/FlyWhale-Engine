#pragma once

#include "FlyWhale/Core/UUID.h"
#include "FlyWhale/Math/Math.h"
#include "FlyWhale/Renderer/SceneCamera.h"
#include "ScriptableEntity.h"

namespace FlyWhale
{

    struct IDComponent
    {
        UUID ID;

        IDComponent() = default;
        IDComponent(const IDComponent&) = default;
        IDComponent(UUID id) : ID(id) {}
    };

    struct TagComponent
    {
        std::string Tag;

        TagComponent() = default;
        TagComponent(const TagComponent&) = default;
        TagComponent(const std::string& tag)
            : Tag(tag) {}
    };

    struct TransformComponent
    {
        Vector3 Translation = { 0.0f, 0.0f, 0.0f };
        Vector3 Rotation = { 0.0f, 0.0f, 0.0f };
        Vector3 Scale = { 1.0f, 1.0f, 1.0f };

        TransformComponent() = default;
        TransformComponent(const TransformComponent&) = default;
        TransformComponent(const Vector3& translation)
            : Translation(translation) {}

        Matrix4 GetTransform() const
        {   
            Matrix4 rotation = Math::Rotate(Matrix4(1.0f), Rotation.x, { 1, 0, 0 })
                             * Math::Rotate(Matrix4(1.0f), Rotation.y, { 0, 1, 0 })
                             * Math::Rotate(Matrix4(1.0f), Rotation.z, { 0, 0, 1 });

            return Math::Translate(glm::mat4(1.0f), Translation)
                 * rotation
                 * Math::Scale(Matrix4(1.0f), Scale);
        }
    };

    struct SpriteRendererComponent
    {
        Vector4 Color{ 1.0f };
        AssetHandle Texture = 0; // 0 = white/untextured quad
        float TilingFactor = 1.0f;

        SpriteRendererComponent() = default;
        SpriteRendererComponent(const SpriteRendererComponent&) = default;
        SpriteRendererComponent(const Vector4& color)
            : Color(color) {}
    };

    struct CameraComponent
    {
        SceneCamera Camera;
        bool Primary = true; // TODO: moving to scene
        bool FixedAspectRatio = false;

        CameraComponent() = default;
        CameraComponent(const CameraComponent&) = default;
    };

    struct NativeScriptComponent
    {
        ScriptableEntity* Instance = nullptr;

        ScriptableEntity*(*InstantiateScript)();
        void (*DestroyScript)(NativeScriptComponent*);

        template<typename T>
        void Bind()
        {
            InstantiateScript = []() { return static_cast<ScriptableEntity*>(new T()); };
            DestroyScript = [](NativeScriptComponent* nsc) { delete nsc->Instance; nsc->Instance = nullptr; };
        }
    };
}