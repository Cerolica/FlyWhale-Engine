#include "fwpch.h"
#include "ShaderCompiler.h"

#include <slang.h>
#include <slang-com-ptr.h>

#include <filesystem>
#include <fstream>
#include <sstream>

#include "FlyWhale/Core/VFS.h"

namespace FlyWhale
{

    static Slang::ComPtr<slang::IGlobalSession> s_GlobalSession;

    static ShaderStage SlangStateToFlyWhaleStage(SlangStage stage)
    {
        switch (stage)
        {
            case SLANG_STAGE_VERTEX:   return ShaderStage::Vertex;
            case SLANG_STAGE_FRAGMENT: return ShaderStage::Fragment;
            case SLANG_STAGE_COMPUTE:  return ShaderStage::Compute;
            default:                   return ShaderStage::None;
        }
    }

    static ShaderUniformType SlangScalarOrVectorToUniformType(slang::TypeLayoutReflection* typeLayout)
    {
        auto kind = typeLayout->getKind();
        auto scalar = typeLayout->getScalarType();

        if (kind == slang::TypeReflection::Kind::Scalar)
        {
            switch (scalar)
            {
                case slang::TypeReflection::ScalarType::Bool:    return ShaderUniformType::Bool;
                case slang::TypeReflection::ScalarType::Int32:   return ShaderUniformType::Int;
                case slang::TypeReflection::ScalarType::UInt32:  return ShaderUniformType::UInt;
                case slang::TypeReflection::ScalarType::Float32: return ShaderUniformType::Float;
                default:                                         return ShaderUniformType::None;
            }
        }

        if (kind == slang::TypeReflection::Kind::Vector && scalar == slang::TypeReflection::ScalarType::Float32)
        {
            size_t count = typeLayout->getElementCount();
            if (count == 2) return ShaderUniformType::Vec2;
            if (count == 3) return ShaderUniformType::Vec3;
            if (count == 4) return ShaderUniformType::Vec4;
        }

        if (kind == slang::TypeReflection::Kind::Matrix && scalar == slang::TypeReflection::ScalarType::Float32)
        {
            size_t rows = typeLayout->getRowCount();
            size_t cols = typeLayout->getColumnCount();
            if (rows == 3 && cols == 3) return ShaderUniformType::Mat3;
            if (rows == 4 && cols == 4) return ShaderUniformType::Mat4;
        }

        return ShaderUniformType::None;
    }

    static void LogDiagnostics(slang::IBlob* diagnosticsBlob, std::string& outError)
    {
        if (!diagnosticsBlob) 
            return;
        
        const char* msg = static_cast<const char*>(diagnosticsBlob->getBufferPointer());
        if (msg && msg[0]  != '\0')
        {
            outError += msg;
            FW_CORE_WARN("Slang Diagnostics:\n{0}", msg);
        }
    }

    static void ReflectSlangProgram(slang::ProgramLayout* layout, ShaderReflectionData& outReflection)
    {
        unsigned paramCount = layout->getParameterCount();
        for (unsigned i = 0; i < paramCount; ++i)
        {
            slang::VariableLayoutReflection* param = layout->getParameterByIndex(i);
            const char* rawName = param->getName();
            if (!rawName)
                continue;

            std::string name = rawName;
            slang::TypeLayoutReflection* typeLayout = param->getTypeLayout();
            auto kind = typeLayout->getKind();

            uint32_t binding = static_cast<uint32_t>(
                param->getOffset(slang::ParameterCategory::DescriptorTableSlot));

            // 1. ConstantBuffer<T> / cbuffer
            if (kind == slang::TypeReflection::Kind::ConstantBuffer)
            {
                slang::TypeLayoutReflection* elemLayout = typeLayout->getElementTypeLayout();
                ShaderBuffer& buffer = outReflection.Buffers[name];
                buffer.Name = name;
                buffer.Binding = binding;
                buffer.Size = static_cast<uint32_t>(elemLayout->getSize());

                unsigned fieldCount = elemLayout->getFieldCount();
                for (unsigned f = 0; f < fieldCount; ++f)
                {
                    slang::VariableLayoutReflection* field = elemLayout->getFieldByIndex(f);
                    std::string fieldName = field->getName();

                    ShaderUniform uniform;
                    uniform.Name = fieldName;
                    uniform.Type = SlangScalarOrVectorToUniformType(field->getTypeLayout());
                    uniform.Offset = static_cast<uint32_t>(field->getOffset());
                    uniform.Size = static_cast<uint32_t>(field->getTypeLayout()->getSize());
                    buffer.Uniforms[fieldName] = uniform;
                }
            }
            // 2. Sampler2D or Sampler2D[N]
            else if (kind == slang::TypeReflection::Kind::Resource)
            {
                ShaderResourceDeclaration res;
                res.Name = name;
                res.Binding = binding;
                res.Count = 1;
                outReflection.Resources[name] = res;
            }
            else if (kind == slang::TypeReflection::Kind::Array)
            {
                slang::TypeLayoutReflection* elemLayout = typeLayout->getElementTypeLayout();
                if (elemLayout && elemLayout->getKind() == slang::TypeReflection::Kind::Resource)
                {
                    ShaderResourceDeclaration res;
                    res.Name = name;
                    res.Binding = binding;
                    res.Count = static_cast<uint32_t>(typeLayout->getElementCount());
                    outReflection.Resources[name] = res;
                }
            }
        }
    }

    void ShaderCompiler::Init()
    {
        FW_PROFILE_FUNCTION();

        SlangResult res = slang::createGlobalSession(s_GlobalSession.writeRef());
        FW_CORE_ASSERT(SLANG_SUCCEEDED(res), "Failed to initialize Slang Global Session!");
        FW_CORE_INFO("Slang ShaderCompiler initialized.");
    }

    void ShaderCompiler::Shutdown()
    {
        FW_PROFILE_FUNCTION();
        s_GlobalSession.setNull();
    }

    ShaderCompilationResult ShaderCompiler::CompileFromFile(
        const std::string& virtualPath,
        const ShaderCompileOptions& options)
    {
        FW_PROFILE_FUNCTION();

        std::filesystem::path resolvedPath = VFS::ResolvePath(virtualPath);
        std::string source = VFS::ReadText(virtualPath);
        if (source.empty())
        {
            ShaderCompilationResult result;
            result.Success = false;
            result.ErrorMessage = "Failed to open or read Slang shader file: " + virtualPath
                                + " (resolved: " + resolvedPath.string() + ")";
            FW_CORE_ERROR("{0}", result.ErrorMessage);
            return result;
        }


        // Automatically add the shader's parent directory to search paths for `import` / `#include`
        ShaderCompileOptions effectiveOptions = options;
        for (auto& sp : effectiveOptions.SearchPaths)
            sp = VFS::ResolvePath(sp).string();

        if (resolvedPath.has_parent_path())
            effectiveOptions.SearchPaths.push_back(resolvedPath.parent_path().string());

        return CompileFromSource(resolvedPath.stem().string(), source, effectiveOptions);
    }

    ShaderCompilationResult ShaderCompiler::CompileFromSource(
        const std::string& moduleName,
        const std::string& source,
        const ShaderCompileOptions& options)
    {
        FW_PROFILE_FUNCTION();
        FW_CORE_ASSERT(s_GlobalSession, "ShaderCompiler::Init() must be called before compiling shaders!");

        ShaderCompilationResult result;

        // Configure Target
        slang::TargetDesc targetDesc = {};
        if (options.Target == ShaderTarget::GLSL_450)
        {
            targetDesc.format = SLANG_GLSL;
            targetDesc.profile = s_GlobalSession->findProfile("glsl_450");
        }
        else if (options.Target == ShaderTarget::SPIRV_1_5)
        {
            targetDesc.format = SLANG_SPIRV;
            targetDesc.profile = s_GlobalSession->findProfile("spirv_1_5");
            targetDesc.flags = SLANG_TARGET_FLAG_GENERATE_SPIRV_DIRECTLY;
        }

        // Configure Search Paths & Preprocessor Macros
        std::vector<const char*> searchPathPtrs;
        searchPathPtrs.reserve(options.SearchPaths.size());
        for (const auto& path : options.SearchPaths)
            searchPathPtrs.push_back(path.c_str());
        
        std::vector<slang::PreprocessorMacroDesc> macroDescs;
        macroDescs.reserve(options.Macros.size());
        for (const auto& [name, value] : options.Macros)
            macroDescs.push_back({ name.c_str(), value.c_str() });

        // Configure Compiler Options
        std::vector<slang::CompilerOptionEntry> compilerOptions;

        slang::CompilerOptionEntry optLevel;
        optLevel.name = slang::CompilerOptionName::Optimization;
        optLevel.value.kind = slang::CompilerOptionValueKind::Int;
        optLevel.value.intValue0 = options.EnableOptimization
            ? SLANG_OPTIMIZATION_LEVEL_DEFAULT
            : SLANG_OPTIMIZATION_LEVEL_NONE;
        compilerOptions.push_back(optLevel);

        if (options.GenerateDebugInfo)
        {
            slang::CompilerOptionEntry debugOpt;
            debugOpt.name = slang::CompilerOptionName::DebugInformation;
            debugOpt.value.kind = slang::CompilerOptionValueKind::Int;
            debugOpt.value.intValue0 = SLANG_DEBUG_INFO_LEVEL_STANDARD;
            compilerOptions.push_back(debugOpt);
        }

        // Create Session
        slang::CompilerOptionEntry matrixLayoutOpt;
        matrixLayoutOpt.name = slang::CompilerOptionName::MatrixLayoutColumn;
        matrixLayoutOpt.value.kind = slang::CompilerOptionValueKind::Int;
        matrixLayoutOpt.value.intValue0 = 1;
        compilerOptions.push_back(matrixLayoutOpt);
        
        slang::SessionDesc sessionDesc = {};
        sessionDesc.targets = &targetDesc;
        sessionDesc.targetCount = 1;
        sessionDesc.searchPaths = searchPathPtrs.data();
        sessionDesc.searchPathCount = static_cast<SlangInt>(searchPathPtrs.size());
        sessionDesc.preprocessorMacros = macroDescs.data();
        sessionDesc.preprocessorMacroCount = static_cast<SlangInt>(macroDescs.size());
        sessionDesc.compilerOptionEntries = compilerOptions.data();
        sessionDesc.compilerOptionEntryCount = static_cast<uint32_t>(compilerOptions.size());

        // CRITICAL: Match GLM / OpenGL column-major matrix layout
        sessionDesc.defaultMatrixLayoutMode = SLANG_MATRIX_LAYOUT_COLUMN_MAJOR;

        Slang::ComPtr<slang::ISession> session;
        if (SLANG_FAILED(s_GlobalSession->createSession(sessionDesc, session.writeRef())))
        {
            result.Success = false;
            result.ErrorMessage = "Failed to create Slang session for module: " + moduleName;
            FW_CORE_ERROR("{0}", result.ErrorMessage);
            return result;
        }

        // Load Module from Source String
        Slang::ComPtr<slang::IBlob> diagnosticsBlob;
        slang::IModule* slangModule = session->loadModuleFromSourceString(
            moduleName.c_str(),
            (moduleName + ".slang").c_str(),
            source.c_str(),
            diagnosticsBlob.writeRef()
        );
        LogDiagnostics(diagnosticsBlob, result.ErrorMessage);

        // 

        if (!slangModule)
        {
            result.Success = false;
            result.ErrorMessage = "Failed to load Slang module: " + moduleName;
            FW_CORE_ERROR("{0}", result.ErrorMessage);
            return result;
        }

        // Discover all [shader("...")] Entry Points in the module
        SlangInt32 entryPointCount = slangModule->getDefinedEntryPointCount();
        if (entryPointCount == 0)
        {
            result.Success = false;
            result.ErrorMessage = "No [shader(\"...\")] entry points found in module: " + moduleName;
            FW_CORE_ERROR("{0}", result.ErrorMessage);
            return result;
        }

        std::vector<Slang::ComPtr<slang::IEntryPoint>> entryPoints;
        std::vector<slang::IComponentType*> componentTypes;
        componentTypes.push_back(slangModule);

        for (SlangInt32 i = 0; i < entryPointCount; i++)
        {
            Slang::ComPtr<slang::IEntryPoint> ep;
            slangModule->getDefinedEntryPoint(i, ep.writeRef());
            entryPoints.push_back(ep);
            componentTypes.push_back(ep.get());
        }

        // Compose & Link Program
        Slang::ComPtr<slang::IComponentType> composedProgram;
        SlangResult composeRes = session->createCompositeComponentType(
            componentTypes.data(),
            static_cast<SlangInt>(componentTypes.size()),
            composedProgram.writeRef(),
            diagnosticsBlob.writeRef()
        );
        LogDiagnostics(diagnosticsBlob, result.ErrorMessage);
        if (SLANG_FAILED(composeRes))
        {
            result.Success = false;
            return result;
        }

        Slang::ComPtr<slang::IComponentType> linkedProgram;
        SlangResult linkRes = composedProgram->link(linkedProgram.writeRef(), diagnosticsBlob.writeRef());
        LogDiagnostics(diagnosticsBlob, result.ErrorMessage);
        if (SLANG_FAILED(linkRes))
        {
            result.Success = false;
            return result;
        }

        // Extract Target Code for Each Entry Point
        slang::ProgramLayout* layout = linkedProgram->getLayout();
        ShaderReflectionData outReflection;
        ReflectSlangProgram(layout, outReflection);
        result.Reflection = outReflection;
        for (SlangInt32 i = 0; i < entryPointCount; i++)
        {
            slang::EntryPointReflection* epReflection = layout->getEntryPointByIndex(i);
            ShaderStage stage = SlangStateToFlyWhaleStage(epReflection->getStage());
            if (stage == ShaderStage::None)
                continue;
            
            Slang::ComPtr<slang::IBlob> targetCodeBlob;
            SlangResult codeRes = linkedProgram->getEntryPointCode(
                i, // entryPointIndex
                0, // targetIndex
                targetCodeBlob.writeRef(),
                diagnosticsBlob.writeRef()
            );
            LogDiagnostics(diagnosticsBlob, result.ErrorMessage);
            if (SLANG_FAILED(codeRes) || !targetCodeBlob)
            {
                result.Success = false;
                return result;
            }

            CompiledShaderStage compiledStage;
            compiledStage.Stage = stage;
            compiledStage.EntryPointName = epReflection->getName();

            if (options.Target == ShaderTarget::GLSL_450)
            {
                compiledStage.GLSLSource.assign(
                    static_cast<const char*>(targetCodeBlob->getBufferPointer()),
                    targetCodeBlob->getBufferSize()
                );
            }
            else if (options.Target == ShaderTarget::SPIRV_1_5)
            {
                size_t wordCount = targetCodeBlob->getBufferSize() / sizeof(uint32_t);
                compiledStage.SPIRVCode.resize(wordCount);
                memcpy(compiledStage.SPIRVCode.data(), 
                       targetCodeBlob->getBufferPointer(), 
                       targetCodeBlob->getBufferSize());
            }

            result.Stages[stage] = std::move(compiledStage);
        }

        result.Success = true;
        return result;
    }
}