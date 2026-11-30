#include "fwpch.h"
#include "OpenGLShader.h"

#include <glad/glad.h>

#include "FlyWhale/Renderer/ShaderCompiler.h"
#include "FlyWhale/Core/VFS.h"
#include "FlyWhale/Renderer/ShaderBindingRules.h"

namespace FlyWhale
{

    namespace
    {
        GLenum ShaderStageToGLType(ShaderStage stage)
        {
            switch (stage)
            {
                case ShaderStage::Vertex:   return GL_VERTEX_SHADER;
                case ShaderStage::Fragment: return GL_FRAGMENT_SHADER;
                case ShaderStage::Compute:  return GL_COMPUTE_SHADER;
                default:                    break;
            }
            FW_CORE_ASSERT(false, "Unsupported ShaderStage for OpenGL!");
            return 0;
        }

        ShaderStage ShaderStageFromString(const std::string& type)
        {
            if (type == "vertex")
                return ShaderStage::Vertex;
            if (type == "fragment" || type == "pixel")
                return ShaderStage::Fragment;
            if (type == "compute")
                return ShaderStage::Compute;

            FW_CORE_ERROR("Unknown shader type directive: '{0}'", type);
            return ShaderStage::None;
        }

        std::string TrimWhitespace(const std::string& str)
        {
            const size_t first = str.find_first_not_of(" \t\r\n");
            if (first == std::string::npos)
                return {};
            const size_t last = str.find_last_not_of(" \t\r\n");
            return str.substr(first, last - first + 1);
        }

        ShaderUniformType GLTypeToShaderUniformType(GLenum type)
        {
            switch (type)
            {
                case GL_BOOL:         return ShaderUniformType::Bool;
                case GL_INT:          return ShaderUniformType::Int;
                case GL_UNSIGNED_INT: return ShaderUniformType::UInt;
                case GL_FLOAT:        return ShaderUniformType::Float;
                case GL_FLOAT_VEC2:   return ShaderUniformType::Vec2;
                case GL_FLOAT_VEC3:   return ShaderUniformType::Vec3;
                case GL_FLOAT_VEC4:   return ShaderUniformType::Vec4;
                case GL_FLOAT_MAT3:   return ShaderUniformType::Mat3;
                case GL_FLOAT_MAT4:   return ShaderUniformType::Mat4;
            }
            return ShaderUniformType::None;
        }

        // Returns std140 byte size for a single element (non-array)
        uint32_t ShaderUniformTypeStd140Size(ShaderUniformType type, uint32_t matrixStride = 16)
        {
            const uint32_t matStride = matrixStride > 0 ? matrixStride : 16u;
            switch (type)
            {
                case ShaderUniformType::Bool:  return 4;
                case ShaderUniformType::Int:   return 4;
                case ShaderUniformType::UInt:  return 4;
                case ShaderUniformType::Float: return 4;
                case ShaderUniformType::Vec2:  return 8;
                case ShaderUniformType::Vec3:  return 12;
                case ShaderUniformType::Vec4:  return 16;
                case ShaderUniformType::Mat3:  return matStride * 3; // 48 bytes in std140!
                case ShaderUniformType::Mat4:  return matStride * 4; // 64 bytes in std140
                default:                       return 0;
            }
        }

        bool IsSamplerType(GLenum type)
        {
            switch (type)
            {
                case GL_SAMPLER_1D:
                case GL_SAMPLER_2D:
                case GL_SAMPLER_3D:
                case GL_SAMPLER_CUBE:
                case GL_SAMPLER_2D_ARRAY:
                case GL_SAMPLER_2D_SHADOW:
                case GL_INT_SAMPLER_2D:
                case GL_UNSIGNED_INT_SAMPLER_2D:
                    return true;
                default:
                    return false;
            }
        }

        ShaderResourceType GLTypeToShaderResourceType(GLenum type)
        {
            switch (type)
            {
                case GL_SAMPLER_2D:
                case GL_SAMPLER_2D_SHADOW:
                case GL_INT_SAMPLER_2D:
                case GL_UNSIGNED_INT_SAMPLER_2D:
                    return ShaderResourceType::Texture2D;
                // Extend these cases if your ShaderResourceType enum supports them:
                // case GL_SAMPLER_CUBE:     return ShaderResourceType::TextureCube;
                // case GL_SAMPLER_2D_ARRAY: return ShaderResourceType::Texture2DArray;
                // case GL_SAMPLER_3D:       return ShaderResourceType::Texture3D;
                default:
                    return ShaderResourceType::Texture2D;
            }
        }

        // Attempts to locate an OpenGL-reflected entry corresponding to a Slang symbol
        // (Slang commonly appends "_0" when emitting GLSL 450).
        template<typename TMap>
        typename TMap::iterator FindMangledEntry(TMap& glMap, const std::string& slangName)
        {
            auto it = glMap.find(slangName);
            if (it != glMap.end())
                return it;

            return glMap.find(slangName + "_0");
        }
    }

    OpenGLShader::OpenGLShader(const std::string& virtualPath)
        : m_VirtualFilePath(virtualPath)
    {
        FW_PROFILE_FUNCTION();

        // engine://shaders/Texture.glsl
        std::filesystem::path path = virtualPath;
        m_Name = path.stem().string(); // Returns the file's name stripped of the extension.

        std::unordered_map<ShaderStage, std::string> shaderSources;
        ShaderReflectionData slangReflection;
        bool hasSlangReflection = false;

        if (path.extension() == ".slang")
        {
            ShaderCompileOptions options;
            options.Target = ShaderTarget::GLSL_450;

            auto result = ShaderCompiler::CompileFromFile(virtualPath, options);
            if (!result.Success)
            {
                FW_CORE_ERROR("Slang shader compilation failed for: '{0}'", virtualPath);
                FW_CORE_ASSERT(false, "Slang shader compilation failed!");
                return;
            }

            slangReflection = std::move(result.Reflection);
            hasSlangReflection = true;

            for (const auto& [stage, compiled] : result.Stages)
            {
                FW_CORE_TRACE("=== Compiled Slang ({0}) [Stage {1}] ===\n{2}",
                    virtualPath, static_cast<uint32_t>(stage), compiled.GLSLSource);
                    
                shaderSources[stage] = compiled.GLSLSource;
            }
        }
        else
        {
            // Legacy #type vertex / #type fragment GLSL path
            std::string source = ReadFile(virtualPath);
            if (source.empty())
            {
                FW_CORE_ERROR("Failed to read shader file: '{0}'", virtualPath);
                return;
            }
            shaderSources = PreProcess(source);
        }

        Compile(shaderSources);
        
        // Legacy GLSL infers descriptor sets from deterministic binding ranges;
        // Slang shaders get exact descriptor sets from Slang reflection below.
        Reflect(/*inferLegacySets=*/ !hasSlangReflection);

        // Reconcile Slang's unmangled names with the binding slots discovered by OpenGL Reflect()
        if (hasSlangReflection)
            ReconcileSlangReflection(slangReflection);
    }
    
    OpenGLShader::OpenGLShader(const std::string& name, const std::string& vertexSrc, const std::string& fragmentSrc)
        : m_Name(name)
    {
        FW_PROFILE_FUNCTION();

        std::unordered_map<ShaderStage, std::string> sources;
        sources[ShaderStage::Vertex]   = vertexSrc;
        sources[ShaderStage::Fragment] = fragmentSrc;

        if (Compile(sources))
            Reflect(/*inferLegacySets=*/ true);
    }

    OpenGLShader::~OpenGLShader() 
    {
        FW_PROFILE_FUNCTION();

        glDeleteProgram(m_RendererID);
    }

    std::string OpenGLShader::ReadFile(const std::string& virtualPath) const
    {
        FW_PROFILE_FUNCTION();
        return VFS::ReadText(virtualPath);
    }

    std::unordered_map<ShaderStage, std::string> OpenGLShader::PreProcess(std::string& source) const
    {
        FW_PROFILE_FUNCTION();

        std::unordered_map<ShaderStage, std::string> shaderSources;

        const char* typeToken = "#type";
        const size_t typeTokenLength = std::strlen(typeToken);
        size_t pos = source.find(typeToken, 0);

        while (pos != std::string::npos)
        {
            const size_t eol = source.find_first_of("\r\n", pos);
            FW_CORE_ASSERT(eol != std::string::npos, "Syntax error: '#type' directive missing newline!");
            if (eol == std::string::npos)
                break;

            const size_t begin = pos + typeTokenLength;
            const std::string typeStr = TrimWhitespace(source.substr(begin, eol - begin));
            const ShaderStage stage = ShaderStageFromString(typeStr);
            FW_CORE_ASSERT(stage != ShaderStage::None, "Invalid shader type specified!");

            const size_t nextLinePos = source.find_first_not_of("\r\n", eol);
            if (nextLinePos == std::string::npos)
            {
                FW_CORE_WARN("Shader '{0}': Empty stage body after '#type {1}'", m_Name, typeStr);
                break;
            }

            pos = source.find(typeToken, nextLinePos);
            if (stage != ShaderStage::None)
            {
                shaderSources[stage] = (pos == std::string::npos)
                    ? source.substr(nextLinePos)
                    : source.substr(nextLinePos, pos - nextLinePos);
            }
        }

        return shaderSources;
    }

    bool OpenGLShader::Compile(std::unordered_map<ShaderStage, std::string>& shaderSources)
    {
        FW_PROFILE_FUNCTION();

        if (shaderSources.empty())
        {
            FW_CORE_ERROR("Shader '{0}': No shader stages provided for compilation!", m_Name);
            return false;
        }

        // Get a program object.
        GLuint program = glCreateProgram();
        //FW_CORE_ASSERT(shaderSources.size() <= 2, "Only support 2 shaders for now");
        std::vector<GLuint> glShaderIDs;
        glShaderIDs.reserve(shaderSources.size());

        auto cleanupFailure = [&]()
        {
            for (GLuint id : glShaderIDs)
            {
                glDetachShader(program, id);
                glDeleteShader(id);
            }
            glDeleteProgram(program);
        };

        for (const auto& [stage, source] : shaderSources)
        {
            const GLenum glType = ShaderStageToGLType(stage);
            if (glType == 0)
            {
                cleanupFailure();
                return false;
            }

            // Create an empty shader handle
            GLuint shader = glCreateShader(glType);

            // Send the shader source code to GL
            // Note that std::string's .c_str is NULL character terminated.
            const GLchar *sourceCStr = source.c_str();
            glShaderSource(shader, 1, &sourceCStr, 0);
            // Compile the shader
            glCompileShader(shader);

            GLint isCompiled = 0;
            glGetShaderiv(shader, GL_COMPILE_STATUS, &isCompiled);
            if(isCompiled == GL_FALSE)
            {
                GLint maxLength = 0;
                glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &maxLength);

                // The maxLength includes the NULL character
                std::vector<GLchar> infoLog(maxLength);
                glGetShaderInfoLog(shader, maxLength, &maxLength, &infoLog[0]);
                
                // We don't need the shader anymore.
                glDeleteShader(shader);
                cleanupFailure();

                FW_CORE_ERROR("Shader '{0}' compilation failure:\n{1}", m_Name, infoLog.data());
                FW_CORE_ASSERT(false, "Shader compilation failure!");
                return false;
            }

            // Attach our shaders to our program
            glAttachShader(program, shader);
            glShaderIDs.push_back(shader);
        }

        // Link our program
        glLinkProgram(program);

        // Note the different functions here: glGetProgram* instead of glGetShader*.
        GLint isLinked = 0;
        glGetProgramiv(program, GL_LINK_STATUS, (int *)&isLinked);
        if (isLinked == GL_FALSE)
        {
            GLint maxLength = 0;
            glGetProgramiv(program, GL_INFO_LOG_LENGTH, &maxLength);

            // The maxLength includes the NULL character
            std::vector<GLchar> infoLog(maxLength);
            glGetProgramInfoLog(program, maxLength, &maxLength, &infoLog[0]);
            
            // We don't need the program anymore.
            cleanupFailure();
            
            FW_CORE_ERROR("Shader '{0}' link failure:\n{1}", m_Name, infoLog.data());
            FW_CORE_ASSERT(false, "Shader link failure!");
            return false;
        }

        // Always detach shaders after a successful link.
        for (GLuint id : glShaderIDs)
        {
            glDetachShader(program, id);
            glDeleteShader(id);
        }
        
        m_RendererID = program;
        m_UniformLocationCache.clear();
        return true;
    }

    void OpenGLShader::Reflect(bool inferLegacySets)
    {
        FW_PROFILE_FUNCTION();

        m_Buffers.clear();
        m_Resources.clear();

        // ------------------------------------------------------------------
        // 1. Reflect Uniform Blocks (UBOs) -> m_Buffers
        // ------------------------------------------------------------------
        std::unordered_set<uint32_t> usedUBOBindings;

        GLint numBlocks = 0;
        glGetProgramInterfaceiv(m_RendererID, GL_UNIFORM_BLOCK, GL_ACTIVE_RESOURCES, &numBlocks);

        for (GLint blockIdx = 0; blockIdx < numBlocks; ++blockIdx)
        {
            // Query block name
            GLint nameLen = 0;
            const GLenum nameProp = GL_NAME_LENGTH;
            glGetProgramResourceiv(m_RendererID, GL_UNIFORM_BLOCK, blockIdx, 1, &nameProp, 1, nullptr, &nameLen);

            std::string blockName(static_cast<size_t>(nameLen), '\0');
            glGetProgramResourceName(m_RendererID, GL_UNIFORM_BLOCK, blockIdx, nameLen, nullptr, blockName.data());
            if (!blockName.empty() && blockName.back() == '\0')
                blockName.pop_back();

            // Query block size, binding, and active uniform count
            const GLenum blockProps[] = { GL_BUFFER_DATA_SIZE, GL_BUFFER_BINDING, GL_NUM_ACTIVE_VARIABLES };
            GLint blockValues[3] = { 0, 0, 0 };
            glGetProgramResourceiv(m_RendererID, GL_UNIFORM_BLOCK, blockIdx, 3, blockProps, 3, nullptr, blockValues);

            const uint32_t binding = static_cast<uint32_t>(blockValues[1]);
            if (!usedUBOBindings.insert(binding).second)
            {
                FW_CORE_WARN("Shader '{0}': Duplicate UBO binding slot {1} on block '{2}'! Check layout(binding = X).",
                    m_Name, binding, blockName);
            }

            ShaderBuffer& buffer = m_Buffers[blockName];
            buffer.Name    = blockName;
            buffer.Size    = static_cast<uint32_t>(blockValues[0]);
            buffer.Binding = binding;
            buffer.Stage   = ShaderStage::All;
            buffer.Set     = inferLegacySets
                ? ShaderBindingRules::ToIndex(ShaderBindingRules::InferSetFromLegacyUBOBinding(binding))
                : InvalidSet;

            GLint numUniforms = blockValues[2];
            if (numUniforms <= 0)
                continue;

            // Get indices of all uniforms inside this block
            std::vector<GLint> uniformIndices(numUniforms);
            GLenum activeVarsProp = GL_ACTIVE_VARIABLES;
            glGetProgramResourceiv(m_RendererID, GL_UNIFORM_BLOCK, blockIdx, 1, &activeVarsProp, numUniforms, nullptr, uniformIndices.data());

            for (GLint uniformIdx : uniformIndices)
            {
                const GLenum uniformProps[] = {
                    GL_NAME_LENGTH,
                    GL_TYPE,
                    GL_OFFSET,
                    GL_ARRAY_SIZE,
                    GL_ARRAY_STRIDE,
                    GL_MATRIX_STRIDE
                };
                GLint uniformValues[6] = { 0, 0, 0, 0, 0, 0 };
                glGetProgramResourceiv(m_RendererID, GL_UNIFORM, uniformIdx, 6, uniformProps, 6, nullptr, uniformValues);

                std::string uniformName(uniformValues[0], '\0');
                glGetProgramResourceName(m_RendererID, GL_UNIFORM, uniformIdx, uniformValues[0], nullptr, uniformName.data());
                if (!uniformName.empty() && uniformName.back() == '\0')
                    uniformName.pop_back();

                // Strip block instance prefix if present (e.g., "Material.u_Color" -> "u_Color")
                size_t dotPos = uniformName.find('.');
                if (dotPos != std::string::npos)
                    uniformName = uniformName.substr(dotPos + 1);
                
                // Strip "[0]" suffix for uniform arrays
                const size_t bracketPos = uniformName.find('[');
                if (bracketPos != std::string::npos)
                    uniformName = uniformName.substr(0, bracketPos);

                const ShaderUniformType type  = GLTypeToShaderUniformType(static_cast<GLenum>(uniformValues[1]));
                const uint32_t offset         = static_cast<uint32_t>(uniformValues[2]);
                const uint32_t arraySize      = static_cast<uint32_t>(std::max(uniformValues[3], 1));
                const uint32_t arrayStride    = static_cast<uint32_t>(std::max(uniformValues[4], 0));
                const uint32_t matrixStride   = static_cast<uint32_t>(std::max(uniformValues[5], 0));

                uint32_t totalSize = 0;
                if (arraySize > 1 && arrayStride > 0)
                    totalSize = arrayStride * arraySize;
                else
                    totalSize = ShaderUniformTypeStd140Size(type, matrixStride) * arraySize;

                ShaderUniform uniform;
                uniform.Name         = uniformName;
                uniform.Type         = type;
                uniform.Offset       = offset;
                uniform.Size         = totalSize;
                uniform.ArraySize    = arraySize;
                uniform.ArrayStride  = arrayStride;
                uniform.MatrixStride = matrixStride;

                buffer.Uniforms[uniformName] = std::move(uniform);
            }
        }

        // ------------------------------------------------------------------
        // 2. Reflect Samplers / Textures -> m_Resources
        // ------------------------------------------------------------------
        std::unordered_set<uint32_t> usedTextureUnits;

        GLint numUniforms = 0;
        glGetProgramInterfaceiv(m_RendererID, GL_UNIFORM, GL_ACTIVE_RESOURCES, &numUniforms);

        for (GLint i = 0; i < numUniforms; ++i)
        {
            const GLenum props[] = { GL_BLOCK_INDEX, GL_TYPE, GL_NAME_LENGTH, GL_ARRAY_SIZE, GL_LOCATION };
            GLint values[5] = { 0, 0, 0, 0, 0 };
            glGetProgramResourceiv(m_RendererID, GL_UNIFORM, i, 5, props, 5, nullptr, values);

            const GLenum glType = static_cast<GLenum>(values[1]);
            // Skip uniforms that belong to a UBO (GL_BLOCK_INDEX != -1) or non-samplers
            if (values[0] != -1 || !IsSamplerType(static_cast<GLenum>(values[1])))
                continue;

            std::string name(static_cast<size_t>(values[2]), '\0');
            glGetProgramResourceName(m_RendererID, GL_UNIFORM, i, values[2], nullptr, name.data());
            if (!name.empty() && name.back() == '\0')
                name.pop_back();
            
            // Strip "[0]" from sampler arrays so Material::Set("u_Textures", ...) matches
            const size_t bracketPos = name.find('[');
            if (bracketPos != std::string::npos)
                name = name.substr(0, bracketPos);

            uint32_t count = static_cast<uint32_t>(values[3]);
            GLint location = values[4];

            // Read the texture unit assigned via layout(binding = X)
            GLint binding = 0;
            if (location != -1)
            {
                glGetUniformiv(m_RendererID, location, &binding);

                // Ensure sampler arrays map to consecutive texture units: [binding, binding + count - 1]
                if (count > 1)
                {
                    std::vector<GLint> units(count);
                    for (uint32_t idx = 0; idx < count; ++idx)
                        units[idx] = binding + static_cast<GLint>(idx);

                    glProgramUniform1iv(m_RendererID, location, static_cast<GLsizei>(count), units.data());
                }
            }

            const uint32_t uBinding = static_cast<uint32_t>(binding);
            for (uint32_t idx = 0; idx < count; ++idx)
            {
                if (!usedTextureUnits.insert(uBinding + idx).second)
                {
                    FW_CORE_WARN("Shader '{0}': Overlapping texture unit {1} on sampler '{2}'! Check layout(binding = X).",
                        m_Name, uBinding + idx, name);
                    break;
                }
            }

            ShaderResourceDeclaration resource;
            resource.Name    = name;
            resource.Binding = uBinding;
            resource.Count   = count;
            resource.Type    = GLTypeToShaderResourceType(glType);
            resource.Stage   = ShaderStage::Fragment;
            resource.Set     = inferLegacySets
                ? ShaderBindingRules::ToIndex(ShaderBindingRules::InferSetFromLegacyTextureBinding(uBinding))
                : InvalidSet;

            m_Resources[name] = std::move(resource);
        }
    }

    void OpenGLShader::ReconcileSlangReflection(const ShaderReflectionData& slangReflection)
    {
        // Build clean maps so mangled OpenGL names (e.g., "u_AlbedoMap_0") are REMOVED, never duplicated.
        std::unordered_map<std::string,  ShaderResourceDeclaration> reconciledResources;
        for (const auto& [slangName, slangRes] : slangReflection.Resources)
        {
            auto it = FindMangledEntry(m_Resources, slangName);
            if (it == m_Resources.end())
                continue; // Optimized out by GLSL linker (inactive resource)

            ShaderResourceDeclaration merged = slangRes;
            merged.Name    = slangName;
            merged.Binding = it->second.Binding; // OpenGL ground-truth flat unit
            merged.Count   = it->second.Count;

            reconciledResources[slangName] = std::move(merged);
            m_Resources.erase(it);
        }

        // Keep any remaining active OpenGL samplers not matched by Slang (with fallback set inference)
        for (auto& [leftoverName, leftoverRes] : m_Resources)
        {
            if (leftoverRes.Set == InvalidSet)
            {
                leftoverRes.Set = ShaderBindingRules::ToIndex(
                    ShaderBindingRules::InferSetFromLegacyTextureBinding(leftoverRes.Binding)
                );
            }
            FW_CORE_TRACE("Shader '{0}': Unmatched GL resource '{1}' (binding {2}) assigned fallback Set {3}",
                m_Name, leftoverName, leftoverRes.Binding, leftoverRes.Set);
            reconciledResources[leftoverName] = std::move(leftoverRes);
        }
        m_Resources = std::move(reconciledResources);

        // Reconcile Uniform Buffers
        std::unordered_map<std::string, ShaderBuffer> reconciledBuffers;
        for (const auto& [slangBufName, slangBuf] : slangReflection.Buffers)
        {
            auto it = FindMangledEntry(m_Buffers, slangBufName);
            if (it == m_Buffers.end())
                continue; // Inactive block

            ShaderBuffer merged;
            merged.Name    = slangBufName;
            merged.Set     = slangBuf.Set;         // Logical DescriptorSet from Slang
            merged.Stage   = slangBuf.Stage;
            merged.Binding = it->second.Binding;   // OpenGL ground-truth flat UBO binding
            merged.Size    = it->second.Size;      // OpenGL ground-truth std140 buffer size

            // Reconcile member names against OpenGL ground-truth offsets/strides
            auto& glUniforms = it->second.Uniforms;
            for (const auto& [slangUniName, slangUni] : slangBuf.Uniforms)
            {
                auto uniIt = FindMangledEntry(glUniforms, slangUniName);
                if (uniIt != glUniforms.end())
                {
                    ShaderUniform mergedUni = uniIt->second; // Trust OpenGL offset/stride/size
                    mergedUni.Name = slangUniName;
                    merged.Uniforms[slangUniName] = std::move(mergedUni);
                    glUniforms.erase(uniIt);
                }
            }

            // Preserve any active GL uniforms that didn't match a Slang name directly
            for (auto& [remName, remUni] : glUniforms)
                merged.Uniforms[remName] = std::move(remUni);

            reconciledBuffers[slangBufName] = std::move(merged);
            m_Buffers.erase(it);
        }

        // Keep any remaining active OpenGL UBOs (fallback set inference)
        for (auto& [leftoverName, leftoverBuf] : m_Buffers)
        {
            if (leftoverBuf.Set == InvalidSet)
            {
                leftoverBuf.Set = ShaderBindingRules::ToIndex(
                    ShaderBindingRules::InferSetFromLegacyUBOBinding(leftoverBuf.Binding));
            }
            FW_CORE_TRACE("Shader '{0}': Unmatched GL UBO '{1}' (binding {2}) assigned fallback Set {3}",
                m_Name, leftoverName, leftoverBuf.Binding, leftoverBuf.Set);
            reconciledBuffers[leftoverName] = std::move(leftoverBuf);
        }
        m_Buffers = std::move(reconciledBuffers);
    }

    int32_t OpenGLShader::GetUniformLocation(const std::string& name) const
    {
        auto it = m_UniformLocationCache.find(name);
        if (it != m_UniformLocationCache.end())
            return it->second;

        const GLint location = glGetUniformLocation(m_RendererID, name.c_str());
        if (location == -1)
            FW_CORE_WARN("Shader '{0}': Uniform '{1}' does not exist or was optimized out.", m_Name, name);

        m_UniformLocationCache[name] = location;
        return location;
    }

    void OpenGLShader::Bind() const 
    {
        FW_PROFILE_FUNCTION();
        glUseProgram(m_RendererID);
    }

    void OpenGLShader::Unbind() const 
    {   
        FW_PROFILE_FUNCTION();
        glUseProgram(0);
    }

    void OpenGLShader::SetInt(const std::string& name, int value)
    {
        FW_PROFILE_FUNCTION();
        UploadUniformInt(name, value);
    }
    
    void OpenGLShader::SetIntArray(const std::string& name, int* values, uint32_t count)
    {
        UploadUniformIntArray(name, values, count);
    }

    void OpenGLShader::SetFloat(const std::string& name, float value)
    {
        FW_PROFILE_FUNCTION();
        UploadUniformFloat(name, value);
    }

    void OpenGLShader::SetFloat2(const std::string& name, const Vector2& values)
    {
        FW_PROFILE_FUNCTION();
        UploadUniformFloat2(name, values);
    }


    void OpenGLShader::SetFloat3(const std::string& name, const Vector3& values) 
    {
        FW_PROFILE_FUNCTION();
        UploadUniformFloat3(name, values);
    }

    void OpenGLShader::SetFloat4(const std::string& name, const Vector4& values) 
    {
        FW_PROFILE_FUNCTION();
        UploadUniformFloat4(name, values);
    }

    void OpenGLShader::SetMat3(const std::string& name, const Matrix3& values) 
    {
        FW_PROFILE_FUNCTION();
        UploadUniformMat3(name, values);
    }

    void OpenGLShader::SetMat4(const std::string& name, const Matrix4& values) 
    {
        FW_PROFILE_FUNCTION();
        UploadUniformMat4(name, values);
    }


    void OpenGLShader::UploadUniformInt(const std::string& name, int value)
    {
        const GLint location = GetUniformLocation(name);
        if (location != -1)
            glProgramUniform1i(m_RendererID, location, value);
    }

    void OpenGLShader::UploadUniformIntArray(const std::string& name, int* values, uint32_t count)
    {
        const GLint location = GetUniformLocation(name);
        if (location != -1)
            glProgramUniform1iv(m_RendererID, location, static_cast<GLsizei>(count), values);
    }

    void OpenGLShader::UploadUniformFloat(const std::string& name, float value)
    {
        const GLint location = GetUniformLocation(name);
        if (location != -1)
            glProgramUniform1f(m_RendererID, location, value);
    }

    void OpenGLShader::UploadUniformFloat2(const std::string& name, const Vector2& values)
    {
        const GLint location = GetUniformLocation(name);
        if (location != -1)
            glProgramUniform2f(m_RendererID, location, values.x, values.y);
    }

    void OpenGLShader::UploadUniformFloat3(const std::string& name, const Vector3& values)
    {
        const GLint location = GetUniformLocation(name);
        if (location != -1)
            glProgramUniform3f(m_RendererID, location, values.x, values.y, values.z);
    }

    void OpenGLShader::UploadUniformFloat4(const std::string& name, const Vector4& values)
    {
        const GLint location = GetUniformLocation(name);
        if (location != -1)
            glProgramUniform4f(m_RendererID, location, values.x, values.y, values.z, values.w);
    }

    void OpenGLShader::UploadUniformMat3(const std::string& name, const Matrix3& matrix)
    {
        const GLint location = GetUniformLocation(name);
        if (location != -1)
            glProgramUniformMatrix3fv(m_RendererID, location, 1, GL_FALSE, glm::value_ptr(matrix));
    }

    void OpenGLShader::UploadUniformMat4(const std::string& name, const Matrix4& matrix)
    {
        const GLint location = GetUniformLocation(name);
        if (location != -1)
            glProgramUniformMatrix4fv(m_RendererID, location, 1, GL_FALSE, glm::value_ptr(matrix));
    }
}