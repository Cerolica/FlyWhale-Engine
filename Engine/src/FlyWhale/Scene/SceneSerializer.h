#pragma once

#include "Scene.h"
#include "FlyWhale/Core/Core.h"

namespace FlyWhale
{

    class SceneSerializer
    {
    public:
        SceneSerializer(const Ref<Scene>& scene);    

        // Saves the scene to a human-readable YAML file (.fwscene)
        void Serialize(const std::string& filepath);

        // Loads a YAML scene file into m_Scene. Returns false if file is invalid/missing.
        bool Deserialize(const std::string& filepath);

        // Stubs for future shipped-game binary format
        void SerializeRuntime(const std::string& filepath);
        bool DeserializeRuntime(const std::string& filepath);
    
    private:
        Ref<Scene> m_Scene;
    };
    
}