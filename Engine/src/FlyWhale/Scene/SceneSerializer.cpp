#include "fwpch.h"
#include "SceneSerializer.h"

#include "Entity.h"
#include "Components.h"
#include "FlyWhale/Core/VFS.h"
#include "FlyWhale/Math/Math.h"

#include <yaml-cpp/yaml.h>
#include <fstream>

// -----------------------------------------------------------------------------
// Custom YAML::convert specializations for FlyWhale Math types (Deserialization)
// -----------------------------------------------------------------------------
namespace YAML
{

    template<>
    struct convert<FlyWhale::Vector2>
    {
        static Node encode(const FlyWhale::Vector2& rhs)
        {
            Node node;
            node.push_back(rhs.x);
            node.push_back(rhs.y);
            node.SetStyle(EmitterStyle::Flow);
            return node;
        }

        static bool decode(const Node& node, FlyWhale::Vector2& rhs)
        {
            if (!node.IsSequence() || node.size() != 2)
                return false;
            
            rhs.x = node[0].as<float>();
            rhs.y = node[1].as<float>();
            return true;
        }

    };

    template<>
    struct convert<FlyWhale::Vector3>
    {
        static Node encode(const FlyWhale::Vector3& rhs)
        {
            Node node;
            node.push_back(rhs.x);
            node.push_back(rhs.y);
            node.push_back(rhs.z);
            node.SetStyle(EmitterStyle::Flow);
            return node;
        }

        static bool decode(const Node& node, FlyWhale::Vector3& rhs)
        {
            if (!node.IsSequence() || node.size() != 3)
                return false;

            rhs.x = node[0].as<float>();
            rhs.y = node[1].as<float>();
            rhs.z = node[2].as<float>();
            return true;
        }
    };

    template<>
    struct convert<FlyWhale::Vector4>
    {
        static Node encode(const FlyWhale::Vector4& rhs)
        {
            Node node;
            node.push_back(rhs.x);
            node.push_back(rhs.y);
            node.push_back(rhs.z);
            node.push_back(rhs.w);
            node.SetStyle(EmitterStyle::Flow);
            return node;
        }

        static bool decode(const Node& node, FlyWhale::Vector4& rhs)
        {
            if (!node.IsSequence() || node.size() != 4)
                return false;

            rhs.x = node[0].as<float>();
            rhs.y = node[1].as<float>();
            rhs.z = node[2].as<float>();
            rhs.w = node[3].as<float>();
            return true;
        }
    };

    template<>
    struct convert<FlyWhale::UUID>
    {
        static Node encode(const FlyWhale::UUID& uuid)
        {
            Node node;
            node.push_back(static_cast<uint64_t>(uuid));
            return node;
        }

        static bool decode(const Node& node, FlyWhale::UUID& uuid)
        {
            uuid = node.as<uint64_t>();
            return true;
        }
    };
}

namespace FlyWhale
{

    // -------------------------------------------------------------------------
    // Custom YAML::Emitter operators for clean inline [x, y, z] formatting
    // -------------------------------------------------------------------------
    YAML::Emitter& operator<<(YAML::Emitter& out, const Vector2& v)
    {
        out << YAML::Flow;
        out << YAML::BeginSeq << v.x << v.y << YAML::EndSeq;
        return out;
    }

    YAML::Emitter& operator<<(YAML::Emitter& out, const Vector3& v)
    {
        out << YAML::Flow;
        out << YAML::BeginSeq << v.x << v.y << v.z << YAML::EndSeq;
        return out;
    }

    YAML::Emitter& operator<<(YAML::Emitter& out, const Vector4& v)
    {
        out << YAML::Flow;
        out << YAML::BeginSeq << v.x << v.y << v.z << v.w << YAML::EndSeq;
        return out;
    }

    SceneSerializer::SceneSerializer(const Ref<Scene>& scene)
        : m_Scene(scene)
    {
    }

    static void SerializeEntity(YAML::Emitter& out, Entity entity)
    {
        FW_CORE_ASSERT(entity.HasComponent<IDComponent>(), "Entity must have an IDComponent to be serialized!");

        out << YAML::BeginMap; // Entity
        out << YAML::Key << "Entity" << YAML::Value << static_cast<uint64_t>(entity.GetUUID());

        if (entity.HasComponent<TagComponent>())
        {
            out << YAML::Key << "TagComponent";
            out << YAML::BeginMap;

            auto& tag = entity.GetComponent<TagComponent>().Tag;
            out << YAML::Key << "Tag" << YAML::Value << tag;

            out << YAML::EndMap;
        }

        if (entity.HasComponent<TransformComponent>())
        {
            out << YAML::Key << "TransformComponent";
            out << YAML::BeginMap;

            auto& tc = entity.GetComponent<TransformComponent>();
            out << YAML::Key << "Translation" << YAML::Value << tc.Translation;
            out << YAML::Key << "Rotation"    << YAML::Value << tc.Rotation;
            out << YAML::Key << "Scale"       << YAML::Value << tc.Scale;

            out << YAML::EndMap;
        }

        if (entity.HasComponent<CameraComponent>())
        {
            out << YAML::Key << "CameraComponent";
            out << YAML::BeginMap;

            auto& cameraComponent = entity.GetComponent<CameraComponent>();
            auto& camera = cameraComponent.Camera;

            out << YAML::Key << "Camera" << YAML::Value;
            out << YAML::BeginMap;
            out << YAML::Key << "ProjectionType"   << YAML::Value << static_cast<int>(camera.GetProjectionType());
            out << YAML::Key << "PerspectiveFOV"   << YAML::Value << camera.GetPerspectiveVerticalFOV();
            out << YAML::Key << "PerspectiveNear"  << YAML::Value << camera.GetPerspectiveNearClip();
            out << YAML::Key << "PerspectiveFar"   << YAML::Value << camera.GetPerspectiveFarClip();
            out << YAML::Key << "OrthographicSize" << YAML::Value << camera.GetOrthographicSize();
            out << YAML::Key << "OrthographicNear" << YAML::Value << camera.GetOrthographicNearClip();
            out << YAML::Key << "OrthographicFar"  << YAML::Value << camera.GetOrthographicFarClip();
            out << YAML::EndMap;

            out << YAML::Key << "Primary"          << YAML::Value << cameraComponent.Primary;
            out << YAML::Key << "FixedAspectRatio" << YAML::Value << cameraComponent.FixedAspectRatio;

            out << YAML::EndMap;
        }

        if (entity.HasComponent<SpriteRendererComponent>())
        {
            out << YAML::Key << "SpriteRendererComponent";
            out << YAML::BeginMap;

            auto& sprite = entity.GetComponent<SpriteRendererComponent>();
            out << YAML::Key << "Color"        << YAML::Value << sprite.Color;
            out << YAML::Key << "Texture"      << YAML::Value << static_cast<uint64_t>(sprite.Texture);
            out << YAML::Key << "TilingFactor" << YAML::Value << sprite.TilingFactor;

            out << YAML::EndMap;
        }

        out << YAML::EndMap; // Entity
    }

    void SceneSerializer::Serialize(const std::string& filepath)
    {
        YAML::Emitter out;
        out << YAML::BeginMap;
        out << YAML::Key << "Scene" << YAML::Value << "Untitled";
        out << YAML::Key << "Entities" << YAML::Value << YAML::BeginSeq;

        // Modern EnTT iteration over all valid entities
        auto view = m_Scene->m_Registry.view<IDComponent>();
        for (auto entityID : view)
        {
            Entity entity = { entityID, m_Scene.get() };
            if (!entity)
                continue;

            SerializeEntity(out, entity);
        }

        out << YAML::EndSeq;
        out << YAML::EndMap;

        std::filesystem::path resolvedPath = VFS::ResolvePath(filepath);
        if (resolvedPath.has_parent_path())
            std::filesystem::create_directories(resolvedPath.parent_path());

        std::ofstream fout(resolvedPath);
        if (!fout.is_open())
        {
            FW_CORE_ERROR("SceneSerializer: Failed to open file for writing: '{0}'", resolvedPath.string());
            return;
        }

        fout << out.c_str();
        FW_CORE_TRACE("SceneSerializer: Saved scene to '{0}'", resolvedPath.string());
    }

    bool SceneSerializer::Deserialize(const std::string& filepath)
    {
        std::filesystem::path resolvedPath = VFS::ResolvePath(filepath);

        YAML::Node data;
        try
        {
            data = YAML::LoadFile(resolvedPath.string());
        }
        catch (const YAML::Exception& e)
        {
            FW_CORE_ERROR("SceneSerializer: Failed to load scene file '{0}'\n     {1}", resolvedPath.string(), e.what());
            return false;
        }

        if (!data["Scene"])
            return false;
        
        std::string sceneName = data["Scene"].as<std::string>();
        FW_CORE_TRACE("SceneSerializer: Deserializing scene '{0}'", sceneName);

        auto entities = data["Entities"];
        if (!entities)
            return true;
        
        for (auto entityNode : entities)
        {
            uint64_t uuid = entityNode["Entity"].as<uint64_t>();

            std::string name;
            if (auto tagComponent = entityNode["TagComponent"])
                name = tagComponent["Tag"].as<std::string>();

            Entity deserializedEntity = m_Scene->CreateEntityWithUUID(uuid, name);

            if (auto transformNode = entityNode["TransformComponent"])
            {
                // Entities already have a TransformComponent from CreateEntityWithUUID
                auto& tc = deserializedEntity.GetComponent<TransformComponent>();
                tc.Translation = transformNode["Translation"].as<Vector3>();
                tc.Rotation    = transformNode["Rotation"].as<Vector3>();
                tc.Scale       = transformNode["Scale"].as<Vector3>();
            }

            if (auto cameraNode = entityNode["CameraComponent"])
            {
                auto& cc = deserializedEntity.AddComponent<CameraComponent>();
                auto cameraProps = cameraNode["Camera"];

                cc.Camera.SetProjectionType(static_cast<SceneCamera::ProjectionType>(cameraProps["ProjectionType"].as<int>()));
                cc.Camera.SetPerspectiveVerticalFOV(cameraProps["PerspectiveFOV"].as<float>());
                cc.Camera.SetPerspectiveNearClip(cameraProps["PerspectiveNear"].as<float>());
                cc.Camera.SetPerspectiveFarClip(cameraProps["PerspectiveFar"].as<float>());
                cc.Camera.SetOrthographicSize(cameraProps["OrthographicSize"].as<float>());
                cc.Camera.SetOrthographicNearClip(cameraProps["OrthographicNear"].as<float>());
                cc.Camera.SetOrthographicFarClip(cameraProps["OrthographicFar"].as<float>());

                cc.Primary          = cameraNode["Primary"].as<bool>();
                cc.FixedAspectRatio = cameraNode["FixedAspectRatio"].as<bool>();
            }

            if (auto spriteNode = entityNode["SpriteRendererComponent"])
            {
                auto& src = deserializedEntity.AddComponent<SpriteRendererComponent>();
                src.Color = spriteNode["Color"].as<Vector4>();
                if (spriteNode["Texture"])
                    src.Texture = spriteNode["Texture"].as<uint64_t>();
                if (spriteNode["TilingFactor"])
                    src.TilingFactor = spriteNode["TilingFactor"].as<float>();
            }
        }

        return true;
    }

    void SceneSerializer::SerializeRuntime(const std::string& filepath)
    {
        FW_CORE_ASSERT(false, "Not implemented yet");
    }

    bool SceneSerializer::DeserializeRuntime(const std::string& filepath)
    {
        FW_CORE_ASSERT(false, "Not implemented yet");
        return false;
    }
}