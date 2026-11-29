#pragma once

#include "FlyWhale/Core/Core.h"
#include "FlyWhale/Renderer/ShaderResourceSet.h" // For ShaderStage enum

#include <string>
#include <vector>
#include <unordered_map>

namespace FlyWhale
{

    enum class ShaderTarget
    {
        GLSL_450,
        SPIRV_1_5
    };

    struct ShaderCompileOptions
    {
        ShaderTarget Target = ShaderTarget::GLSL_450;
        std::vector<std::string> SearchPaths = { "engine://shaders" };
        std::unordered_map<std::string, std::string> Macros;
        bool EnableOptimization = true;
        bool GenerateDebugInfo = false;
    };

    struct CompiledShaderStage
    {
        ShaderStage Stage;
        std::string EntryPointName;
        std::string GLSLSource;          // Populated when Target == GLSL_450
        std::vector<uint32_t> SPIRVCode; // Populated when Target == SPIRV_1_5
    };

    struct ShaderReflectionData
    {
        std::unordered_map<std::string, ShaderBuffer> Buffers;
        std::unordered_map<std::string, ShaderResourceDeclaration> Resources;
    };

    struct ShaderCompilationResult
    {
        bool Success = false;
        std::string ErrorMessage;
        std::unordered_map<ShaderStage, CompiledShaderStage> Stages;
        ShaderReflectionData Reflection;
    };

    class ShaderCompiler
    {
    public:
        static void Init();
        static void Shutdown();

        // Compiles a .slang file from disk into all discovered shader stages
        static ShaderCompilationResult CompileFromFile(
            const std::string& filepath,
            const ShaderCompileOptions& options = {});

        // Compiles raw Slang source code in memory
        static ShaderCompilationResult CompileFromSource(
            const std::string& moduleName,
            const std::string& source,
            const ShaderCompileOptions& options = {});
    };
}