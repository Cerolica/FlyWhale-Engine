#include "fwpch.h"
#include "OpenGLShader.h"

#include <glad/glad.h>
#include <filesystem>

#include "FlyWhale/Renderer/ShaderCompiler.h"
#include "FlyWhale/Core/VFS.h"

namespace FlyWhale
{

    static ShaderUniformType GLTypeToShaderUniformType(GLenum type)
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

    static uint32_t ShaderUniformTypeSize(ShaderUniformType type)
    {
        switch (type)
        {
            case ShaderUniformType::Bool:  return 4; // std140 bool is 4 bytes
            case ShaderUniformType::Int:   return 4;
            case ShaderUniformType::UInt:  return 4;
            case ShaderUniformType::Float: return 4;
            case ShaderUniformType::Vec2:  return 4 * 2;
            case ShaderUniformType::Vec3:  return 4 * 3;
            case ShaderUniformType::Vec4:  return 4 * 4;
            case ShaderUniformType::Mat3:  return 4 * 3 * 3;
            case ShaderUniformType::Mat4:  return 4 * 4 * 4;
            default:                       return 0;
        }
    }

    static bool IsSamplerType(GLenum type)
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
        }
        return false;
    }

    void OpenGLShader::Reflect()
    {
        FW_PROFILE_FUNCTION();

        m_Buffers.clear();
        m_Resources.clear();

        // ------------------------------------------------------------------
        // 1. Reflect Uniform Blocks (UBOs) -> m_Buffers
        // ------------------------------------------------------------------
        GLint numBlocks = 0;
        glGetProgramInterfaceiv(m_RendererID, GL_UNIFORM_BLOCK, GL_ACTIVE_RESOURCES, &numBlocks);

        for (GLint blockIdx = 0; blockIdx < numBlocks; ++blockIdx)
        {
            // Query block name
            GLint nameLen = 0;
            GLenum nameProp = GL_NAME_LENGTH;
            glGetProgramResourceiv(m_RendererID, GL_UNIFORM_BLOCK, blockIdx, 1, &nameProp, 1, nullptr, &nameLen);

            std::string blockName(nameLen, '\0');
            glGetProgramResourceName(m_RendererID, GL_UNIFORM_BLOCK, blockIdx, nameLen, nullptr, blockName.data());
            if (!blockName.empty() && blockName.back() == '\0')
                blockName.pop_back();

            // Query block size, binding, and active uniform count
            const GLenum blockProps[] = { GL_BUFFER_DATA_SIZE, GL_BUFFER_BINDING, GL_NUM_ACTIVE_VARIABLES };
            GLint blockValues[3] = { 0, 0, 0 };
            glGetProgramResourceiv(m_RendererID, GL_UNIFORM_BLOCK, blockIdx, 3, blockProps, 3, nullptr, blockValues);

            ShaderBuffer& buffer = m_Buffers[blockName];
            buffer.Name = blockName;
            buffer.Size = static_cast<uint32_t>(blockValues[0]);
            buffer.Binding = static_cast<uint32_t>(blockValues[1]);

            GLint numUniforms = blockValues[2];
            if (numUniforms <= 0)
                continue;

            // Get indices of all uniforms inside this block
            std::vector<GLint> uniformIndices(numUniforms);
            GLenum activeVarsProp = GL_ACTIVE_VARIABLES;
            glGetProgramResourceiv(m_RendererID, GL_UNIFORM_BLOCK, blockIdx, 1, &activeVarsProp, numUniforms, nullptr, uniformIndices.data());

            for (GLint uniformIdx : uniformIndices)
            {
                const GLenum uniformProps[] = { GL_NAME_LENGTH, GL_TYPE, GL_OFFSET, GL_ARRAY_SIZE };
                GLint uniformValues[4] = { 0, 0, 0, 0 };
                glGetProgramResourceiv(m_RendererID, GL_UNIFORM, uniformIdx, 4, uniformProps, 4, nullptr, uniformValues);

                std::string uniformName(uniformValues[0], '\0');
                glGetProgramResourceName(m_RendererID, GL_UNIFORM, uniformIdx, uniformValues[0], nullptr, uniformName.data());
                if (!uniformName.empty() && uniformName.back() == '\0')
                    uniformName.pop_back();

                // Strip block instance prefix if present (e.g., "Material.u_Color" -> "u_Color")
                size_t dotPos = uniformName.find('.');
                if (dotPos != std::string::npos)
                    uniformName = uniformName.substr(dotPos + 1);

                ShaderUniformType type = GLTypeToShaderUniformType(static_cast<GLenum>(uniformValues[1]));
                uint32_t offset = static_cast<uint32_t>(uniformValues[2]);
                uint32_t arraySize = static_cast<uint32_t>(uniformValues[3]);

                ShaderUniform uniform;
                uniform.Name = uniformName;
                uniform.Type = type;
                uniform.Offset = offset;
                uniform.Size = ShaderUniformTypeSize(type) * arraySize;

                buffer.Uniforms[uniformName] = uniform;
            }
        }

        // ------------------------------------------------------------------
        // 2. Reflect Samplers / Textures -> m_Resources
        // ------------------------------------------------------------------
        GLint numUniforms = 0;
        glGetProgramInterfaceiv(m_RendererID, GL_UNIFORM, GL_ACTIVE_RESOURCES, &numUniforms);

        for (GLint i = 0; i < numUniforms; ++i)
        {
            const GLenum props[] = { GL_BLOCK_INDEX, GL_TYPE, GL_NAME_LENGTH, GL_ARRAY_SIZE, GL_LOCATION };
            GLint values[5] = { 0, 0, 0, 0, 0 };
            glGetProgramResourceiv(m_RendererID, GL_UNIFORM, i, 5, props, 5, nullptr, values);

            // Skip uniforms that belong to a UBO (GL_BLOCK_INDEX != -1)
            if (values[0] != -1 || !IsSamplerType(static_cast<GLenum>(values[1])))
                continue;

            GLenum type = static_cast<GLenum>(values[1]);
            if (!IsSamplerType(type))
                continue;

            std::string name(values[2], '\0');
            glGetProgramResourceName(m_RendererID, GL_UNIFORM, i, values[2], nullptr, name.data());
            if (!name.empty() && name.back() == '\0')
                name.pop_back();

            // OpenGL reports sampler arrays as "u_Textures[0]" — strip "[0]" so Material::Set("u_Textures", ...) matches
            size_t bracketPos = name.find('[');
            if (bracketPos != std::string::npos)
                name = name.substr(0, bracketPos);

            uint32_t count = static_cast<uint32_t>(values[3]);
            GLint location = values[4];

            // Read the texture unit assigned via layout(binding = X)
            GLint binding = 0;
            if (location != -1)
            {
                glGetUniformiv(m_RendererID, location, &binding);

                // Guarantee sampler arrays map to consecutive texture units: [binding, binding + count - 1]
                if (count > 1)
                {
                    std::vector<GLint> units(count);
                    for (uint32_t idx = 0; idx < count; ++idx)
                        units[idx] = binding + static_cast<GLint>(idx);

                    glProgramUniform1iv(m_RendererID, location, static_cast<GLsizei>(count), units.data());
                }
            }
            ShaderResourceDeclaration resource;
            resource.Name = name;
            resource.Binding = static_cast<uint32_t>(binding);
            resource.Count = count;

            m_Resources[name] = resource;
        }
    }

    static GLenum ShaderTypeFromString(const std::string& type)
    {
        if (type == "vertex") 
            return GL_VERTEX_SHADER;
        if (type == "fragment" || type == "pixel")
            return GL_FRAGMENT_SHADER;

        FW_CORE_ASSERT(false, "Unkown shader type!");
        return 0;
    }

    OpenGLShader::OpenGLShader(const std::string& virutalPath)
        : m_VirutalFilePath(virutalPath)
    {
        FW_PROFILE_FUNCTION();

        // assets/shaders/Texture.glsl
        std::filesystem::path path = virutalPath;
        m_Name = path.stem().string(); // Returns the file's name stripped of the extension.

        std::unordered_map<GLenum, std::string> shaderSources;
        ShaderReflectionData slangReflection;
        bool hasSlangReflection = false;

        if (path.extension() == ".slang")
        {
            ShaderCompileOptions options;
            options.Target = ShaderTarget::GLSL_450;

            auto result = ShaderCompiler::CompileFromFile(virutalPath, options);
            FW_CORE_ASSERT(result.Success, "Slang shader compilation failed for: " + virutalPath);
            slangReflection = std::move(result.Reflection);
            hasSlangReflection = true;

            for (const auto& [stage, compiled] : result.Stages)
            {
                FW_CORE_TRACE("=== Compiled Slang ({0}) [Stage {1}] ===\n{2}",
                    virutalPath, static_cast<uint32_t>(stage), compiled.GLSLSource);
                    
                if (stage == ShaderStage::Vertex)
                    shaderSources[GL_VERTEX_SHADER] = compiled.GLSLSource;
                else if (stage == ShaderStage::Fragment)
                    shaderSources[GL_FRAGMENT_SHADER] = compiled.GLSLSource;
                else if (stage == ShaderStage::Compute)
                    shaderSources[GL_COMPUTE_SHADER] = compiled.GLSLSource;
            }
        }
        else
        {
            // Legacy #type vertex / #type fragment GLSL path
            std::string source = ReadFile(virutalPath);
            shaderSources = PreProcess(source);
        }

        Compile(shaderSources);
        
        // Reconcile Slang's unmangled names with the binding slots discovered by OpenGL Reflect()
        if (hasSlangReflection)
        {
            for (const auto& [slangName, slangRes] : slangReflection.Resources)
            {
                auto it = m_Resources.find(slangName);
                if (it == m_Resources.end())
                    it = m_Resources.find(slangName + "_0");

                if (it != m_Resources.end())
                {
                    ShaderResourceDeclaration merged = slangRes;
                    merged.Binding = it->second.Binding;
                    merged.Count   = it->second.Count;
                    m_Resources[slangName] = merged;
                }
            }

            for (const auto& [slangBufName, slangBuf] : slangReflection.Buffers)
            {
                auto it = m_Buffers.find(slangBufName);
                if (it == m_Buffers.end())
                    it = m_Buffers.find(slangBufName + "_0");

                if (it != m_Buffers.end())
                {
                    ShaderBuffer merged = slangBuf;
                    merged.Binding = it->second.Binding;
                    m_Buffers[slangBufName] = merged;
                }
            }
        }
    }
    
    OpenGLShader::OpenGLShader(const std::string& name, const std::string& vertexSrc, const std::string& fragmentSrc)
        : m_Name(name)
    {
        FW_PROFILE_FUNCTION();

        std::unordered_map<GLenum, std::string> sources;
        sources[GL_VERTEX_SHADER] = vertexSrc;
        sources[GL_FRAGMENT_SHADER] = fragmentSrc;
        Compile(sources);
    }

    OpenGLShader::~OpenGLShader() 
    {
        FW_PROFILE_FUNCTION();

        glDeleteProgram(m_RendererID);
    }

    std::string OpenGLShader::ReadFile(const std::string& virtualPath)
    {
        FW_PROFILE_FUNCTION();

        return VFS::ReadText(virtualPath);
    }

    std::unordered_map<GLenum, std::string> OpenGLShader::PreProcess(std::string& source)
    {
        FW_PROFILE_FUNCTION();

        std::unordered_map<GLenum, std::string> shaderSources;

        const char* typeToken = "#type";
        size_t typeTokenLegth = strlen(typeToken);
        size_t pos = source.find(typeToken, 0);
        while (pos != std::string::npos)
        {
            size_t eol = source.find_first_of("\r\n", pos);
            FW_CORE_ASSERT(eol != std::string::npos, "Syntax error");
            size_t begin = pos + typeTokenLegth + 1;
            std::string type = source.substr(begin, eol - begin);
            FW_CORE_ASSERT(ShaderTypeFromString(type), "Invalid shader type specified");

            size_t nextLinePos = source.find_first_not_of("\r\n", eol);
            pos = source.find(typeToken, nextLinePos);
            shaderSources[ShaderTypeFromString(type)] = source.substr(nextLinePos, pos - (nextLinePos == std::string::npos ? source.size() - 1 : nextLinePos));
        }

        return shaderSources;
    }

    void OpenGLShader::Compile(std::unordered_map<GLenum, std::string>& shaderSources)
    {
        FW_PROFILE_FUNCTION();

        // Get a program object.
        GLuint program = glCreateProgram();
        //FW_CORE_ASSERT(shaderSources.size() <= 2, "Only support 2 shaders for now");
        std::vector<GLuint> glShaderIDs;
        glShaderIDs.reserve(shaderSources.size());


        // kv : key value
        for (const auto& [type, source] : shaderSources)
        {
            // Create an empty shader handle
            GLuint shader = glCreateShader(type);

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

                FW_CORE_ERROR("{0}", infoLog.data());
                FW_CORE_ASSERT(false, "Shader compliation failure!");
                return;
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
            for (GLuint id : glShaderIDs)
            {
                glDetachShader(program, id);
                glDeleteShader(id);
            }
            glDeleteProgram(program);
            

            FW_CORE_ERROR("{0}", infoLog.data());
            FW_CORE_ASSERT(false, "Shader link failure!");
            return;
        }

        // Always detach shaders after a successful link.
        for (GLuint id : glShaderIDs)
        {
            glDetachShader(program, id);
            glDeleteShader(id);
        }
        
        m_RendererID = program;
        Reflect();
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
        GLint location = glGetUniformLocation(m_RendererID, name.c_str());
        glUniform1i(location, value);
    }

    void OpenGLShader::UploadUniformIntArray(const std::string& name, int* values, uint32_t count)
    {
        GLint location = glGetUniformLocation(m_RendererID, name.c_str());
        glUniform1iv(location, count, values);
    }

    void OpenGLShader::UploadUniformFloat(const std::string& name, float value)
    {
        GLint location = glGetUniformLocation(m_RendererID, name.c_str());
        glUniform1f(location, value);
    }

    void OpenGLShader::UploadUniformFloat2(const std::string& name, const Vector2& values)
    {
        GLint location = glGetUniformLocation(m_RendererID, name.c_str());
        glUniform2f(location, values.x, values.y);
    }

    void OpenGLShader::UploadUniformFloat3(const std::string& name, const Vector3& values)
    {
        GLint location = glGetUniformLocation(m_RendererID, name.c_str());
        glUniform3f(location, values.x, values.y, values.z);
    }

    void OpenGLShader::UploadUniformFloat4(const std::string& name, const Vector4& values)
    {
        GLint location = glGetUniformLocation(m_RendererID, name.c_str());
        glUniform4f(location, values.x, values.y, values.z, values.w);
    }

    void OpenGLShader::UploadUniformMat3(const std::string& name, const Matrix3& matrix)
    {
        GLint location = glGetUniformLocation(m_RendererID, name.c_str());
        glUniformMatrix3fv(location, 1, GL_FALSE, glm::value_ptr(matrix));
    }

    void OpenGLShader::UploadUniformMat4(const std::string& name, const Matrix4& matrix)
    {
        GLint location = glGetUniformLocation(m_RendererID, name.c_str());
        glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(matrix));
    }
}