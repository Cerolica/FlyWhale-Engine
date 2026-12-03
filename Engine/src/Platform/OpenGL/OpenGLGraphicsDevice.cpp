#include "fwpch.h"
#include "OpenGLGraphicsDevice.h"

#include <algorithm>
#include "Platform/OpenGL/OpenGLGPUBuffer.h"
#include "Platform/OpenGL/OpenGLShader.h"
#include "Platform/OpenGL/OpenGLShaderResourceSet.h"
#include "Platform/OpenGL/OpenGLTexture.h"
#include "Platform/OpenGL/OpenGLRenderPipeline.h"
#include "Platform/OpenGL/OpenGLRenderCommandBuffer.h"
#include "Platform/OpenGL/OpenGLSwapChain.h"

namespace FlyWhale
{

    namespace
    {
        void APIENTRY OpenGLDebugMessageCallback(
            GLenum source,
            GLenum type,
            GLuint id,
            GLenum severity,
            GLsizei /*length*/,
            const GLchar* message,
            const void* /*userParam*/)
        {
            // Ignore non-significant driver informational notifications 
            // (e.g., buffer memory placement hints)
            if (severity == GL_DEBUG_SEVERITY_NOTIFICATION)
                return;
            
            const char* sourceStr = "Unknown";
            switch (source)
            {
                case GL_DEBUG_SOURCE_API: 
                    sourceStr = "API";             break;
                case GL_DEBUG_SOURCE_WINDOW_SYSTEM:   
                    sourceStr = "Window System";   break;
                case GL_DEBUG_SOURCE_SHADER_COMPILER: 
                    sourceStr = "Shader Compiler"; break;
                case GL_DEBUG_SOURCE_THIRD_PARTY:     
                    sourceStr = "Third Party";     break;
                case GL_DEBUG_SOURCE_APPLICATION:     
                    sourceStr = "Application";     break;
                case GL_DEBUG_SOURCE_OTHER:           
                    sourceStr = "Other";           break;
            }

            const char* typeStr = "Unknown";
            switch (type)
            {
                case GL_DEBUG_TYPE_ERROR:               
                    typeStr = "Error";               break;
                case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: 
                    typeStr = "Deprecated Behavior"; break;
                case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:  
                    typeStr = "Undefined Behavior";  break;
                case GL_DEBUG_TYPE_PORTABILITY:         
                    typeStr = "Portability";         break;
                case GL_DEBUG_TYPE_PERFORMANCE:         
                    typeStr = "Performance";         break;
                case GL_DEBUG_TYPE_MARKER:              
                    typeStr = "Marker";              break;
                case GL_DEBUG_TYPE_OTHER:               
                    typeStr = "Other";               break;
            }

            switch (severity)
            {
                case GL_DEBUG_SEVERITY_HIGH:
                    FW_CORE_ERROR(
                        "[OpenGL {0} | {1} | #{2}]: {3}", 
                        sourceStr, typeStr, id, message
                    );
                    FW_CORE_ASSERT(false, "High-severity OpenGL error!");
                    break;
                case GL_DEBUG_SEVERITY_MEDIUM:
                    FW_CORE_WARN(
                        "[OpenGL {0} | {1} | #{2}]: {3}", 
                        sourceStr, typeStr, id, message
                    );
                    break;
                case GL_DEBUG_SEVERITY_LOW:
                    FW_CORE_TRACE(
                        "[OpenGL {0} | {1} | #{2}]: {3}", 
                        sourceStr, typeStr, id, message
                    );
                    break;
            }
        }
    }

    OpenGLGraphicsDevice::OpenGLGraphicsDevice(
        const GraphicsDeviceSpecification& spec)
        : m_Spec(spec)
    {
        FW_PROFILE_FUNCTION();

        m_Spec.FramesInFlight = std::clamp(m_Spec.FramesInFlight, 1u, 4u);
        
        // Set s_Instance early so helper allocators created below can query
        // GraphicsDevice::Get()
        SetActive(this);

        if (m_Spec.EnableValidation)
            InitDebugMessenger();
        
        QueryCapabilities();

        // Initialize per-frame-in-flight fence ring and deferred deletion 
        // buckets
        m_FrameFences.resize(m_Spec.FramesInFlight, nullptr);
        m_DeletionQueue.Init(m_Spec.FramesInFlight);

        // Split DynamicRingSize evenly between transient UBOs (Set 0/3) and 
        // dynamic batch vertices
        const uint64_t halfRingBytes = 
            std::max<uint64_t>(m_Spec.DynamicRingSize / 2, 64 * 1024);
        m_DynamicUniformAllocator.Init(
            halfRingBytes, 
            BufferUsage::Uniform, 
            "DeviceDynamicUBORing"
        );
        m_DynamicVertexAllocator.Init(
            halfRingBytes,
            BufferUsage::Vertex,
            "DeviceDynamicVertexRing"
        );

        FW_CORE_INFO("OpenGLGraphicsDevice initialized:");
        FW_CORE_INFO("  Vendor:  {0}", m_Capabilities.VendorName);
        FW_CORE_INFO("  Device:  {0}", m_Capabilities.DeviceName);
        FW_CORE_INFO("  Version: {0}", m_Capabilities.APIVersion);
        FW_CORE_INFO(
            "  UBO Offset Alignment: {0} bytes | "
              "SSBO Offset Alignment: {1} bytes",
            m_Capabilities.MinUniformBufferOffsetAlignment,
            m_Capabilities.MinStorageBufferOffsetAlignment);
    
    }

    OpenGLGraphicsDevice::~OpenGLGraphicsDevice()
    {
        FW_PROFILE_FUNCTION();

        WaitIdle();

        // Release ring buffers before shutting down the deletion queue so 
        // their GL buffers are freed cleanly
        m_DynamicUniformAllocator.Shutdown();
        m_DynamicVertexAllocator.Shutdown();

        for (GLsync& fence : m_FrameFences)
        {
            if (fence != nullptr)
            {
                glDeleteSync(fence);
                fence = nullptr;
            }
        }

        m_DeletionQueue.Shutdown();

        
    }

    void OpenGLGraphicsDevice::InitDebugMessenger()
    {
        if (glDebugMessageCallback == nullptr)
            return;
        
        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glDebugMessageCallback(OpenGLDebugMessageCallback, nullptr);
        glDebugMessageControl(
            GL_DONT_CARE, 
            GL_DONT_CARE, 
            GL_DEBUG_SEVERITY_NOTIFICATION, 
            0, 
            nullptr, 
            GL_FALSE
        );
    }

    void OpenGLGraphicsDevice::QueryCapabilities()
    {
        const GLubyte* vendor   = glGetString(GL_VENDOR);
        const GLubyte* renderer = glGetString(GL_RENDERER);
        const GLubyte* version  = glGetString(GL_VERSION);

        m_Capabilities.VendorName = vendor
            ? reinterpret_cast<const char*>(vendor)
            : "Unknown";
        m_Capabilities.DeviceName = renderer 
            ? reinterpret_cast<const char*>(renderer) 
            : "Unknown OpenGL Device";
        m_Capabilities.APIVersion = version  
            ? reinterpret_cast<const char*>(version)  
            : "Unknown OpenGL Version";
        
        GLint intVal = 0;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &intVal);
        m_Capabilities.MaxTexture2DSize = static_cast<uint32_t>(intVal);

        glGetIntegerv(GL_MAX_CUBE_MAP_TEXTURE_SIZE, &intVal);
        m_Capabilities.MaxTextureCubeSize = static_cast<uint32_t>(intVal);

        glGetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS, &intVal);
        m_Capabilities.MaxTextureArrayLayers = static_cast<uint32_t>(intVal);

        glGetIntegerv(GL_MAX_COLOR_ATTACHMENTS, &intVal);
        m_Capabilities.MaxColorAttachments = static_cast<uint32_t>(intVal);

        // OpenGL 4.5 exposes flat bindings rather than descriptor sets; keep 
        // logical engine limit at 4
        m_Capabilities.MaxBoundDescriptorSets = 4;

        GLint64 int64Val = 0;
        for (GLuint i = 0; i < 3; ++i)
        {
            glGetInteger64i_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, i, &int64Val);
            m_Capabilities.MaxComputeWorkGroupCount[i] = 
                static_cast<uint32_t>(int64Val);

            glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, i, &intVal);
            m_Capabilities.MaxComputeWorkGroupSize[i] = 
                static_cast<uint32_t>(intVal);
        }

        glGetIntegerv(GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS, &intVal);
        m_Capabilities.MaxComputeWorkGroupInvocations = 
            static_cast<uint32_t>(intVal);
        
        // Critical hardware alignments for ring buffer sub-allocations
        glGetIntegerv(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT, &intVal);
        m_Capabilities.MinUniformBufferOffsetAlignment = 
            static_cast<uint64_t>(std::max(intVal, 1));
        
        glGetIntegerv(GL_SHADER_STORAGE_BUFFER_OFFSET_ALIGNMENT, &intVal);
        m_Capabilities.MinStorageBufferOffsetAlignment = 
            static_cast<uint64_t>(std::max(intVal, 1));

        glGetIntegerv(GL_MAX_UNIFORM_BLOCK_SIZE, &intVal);
        m_Capabilities.MaxUniformBufferRange = 
            static_cast<uint64_t>(std::max(intVal, 16384));

        // Version OpenGL 4.6 or above doesn't need this check, but version 
        // before that need this check, currently glad is using OpenGL version
        // 4.6 but the setting is intend to work on 4.5(shader compiler and
        // stuff), so will disable this by now
        // TODO: FIX THIS
        /*
        if (GLAD_GL_ARB_texture_filter_anisotropic || 
            GLAD_GL_EXT_texture_filter_anisotropic)
        {
            GLfloat maxAniso = 1.0f;
            glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY, &maxAniso);
            m_Capabilities.MaxSamplerAnisotropy = maxAniso;
        }
        */

        m_Capabilities.TimestampPeriodNanoseconds = 1.0f; // OpenGL timer queries already return nanoseconds
        m_Capabilities.SupportsCompute            = true;
        m_Capabilities.SupportsPersistentMapping  = true;
        m_Capabilities.SupportsIndirectDraw       = true;
        //m_Capabilities.SupportsBindlessTextures   = (GLAD_GL_ARB_bindless_texture != 0);
        m_Capabilities.SupportsTimestampQueries   = true;
    }

    void OpenGLGraphicsDevice::WaitForFrameFence(uint32_t frameIndex)
    {
        GLsync& fence = m_FrameFences[frameIndex];
        if (fence == nullptr)
            return;

        // Block until the GPU has finished reading frameIndex's ring buffer 
        // & deleted resources
        constexpr GLuint64 timeoutNs = 1'000'000'000ULL;// 1 second safety spin
        GLenum waitResult = glClientWaitSync(
            fence, 
            GL_SYNC_FLUSH_COMMANDS_BIT, 
            timeoutNs
        );
        while (waitResult == GL_TIMEOUT_EXPIRED)
        {
            waitResult = glClientWaitSync(
                fence, 
                GL_SYNC_FLUSH_COMMANDS_BIT, 
                timeoutNs
            );
        }

        FW_CORE_ASSERT(
            waitResult != GL_WAIT_FAILED, 
            "OpenGLGraphicsDevice: glClientWaitSync failed!"
        );

        glDeleteSync(fence);
        fence = nullptr;
    }

    void OpenGLGraphicsDevice::BeginFrame()
    {
        FW_PROFILE_FUNCTION();

        // 1. Ensure the GPU has completed previous work for this 
        // frame-in-flight slot
        WaitForFrameFence(m_CurrentFrameIndex);

        // 2. Now safe to free GPU objects destroyed `FramesInFlight` frames
        // ago
        m_DeletionQueue.FlushFrame(m_CurrentFrameIndex);

        // 3. Reset transient ring allocators for this frame slot
        m_DynamicUniformAllocator.BeginFrame(m_CurrentFrameIndex);
        m_DynamicVertexAllocator.BeginFrame(m_CurrentFrameIndex);
    }

    void OpenGLGraphicsDevice::EndFrame()
    {
        FW_PROFILE_FUNCTION();

        // Insert a GPU fence marking the end of all commands submitted during
        // m_CurrentFrameIndex
        if (m_FrameFences[m_CurrentFrameIndex] != nullptr)
            glDeleteSync(m_FrameFences[m_CurrentFrameIndex]);

        m_FrameFences[m_CurrentFrameIndex] = 
            glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);

        // Advance ring slot
        m_CurrentFrameIndex = (m_CurrentFrameIndex + 1) % m_Spec.FramesInFlight;
    }

    void OpenGLGraphicsDevice::WaitIdle()
    {
        FW_PROFILE_FUNCTION();

        glFinish();

        for (uint32_t i = 0; i < m_FrameFences.size(); ++i)
        {
            if (m_FrameFences[i] != nullptr)
            {
                glDeleteSync(m_FrameFences[i]);
                m_FrameFences[i] = nullptr;
            }
        }
    }

    Ref<GPUBuffer> OpenGLGraphicsDevice::CreateBuffer(const GPUBufferSpecification& spec)
    {
        return CreateRef<OpenGLGPUBuffer>(spec);
    }

    Ref<Texture2D> OpenGLGraphicsDevice::CreateTexture2D(const TextureSpecification& spec)
    {
        return CreateRef<OpenGLTexture2D>(spec);
    }

    Ref<Shader> OpenGLGraphicsDevice::CreateShader(const std::string& virtualPath)
    {
        return CreateRef<OpenGLShader>(virtualPath);
    }

    Ref<ShaderResourceSetLayout> OpenGLGraphicsDevice::CreateShaderResourceSetLayout(
        const ShaderResourceSetLayoutSpecification& spec)
    {
        return CreateRef<OpenGLShaderResourceSetLayout>(spec);
    }

    Ref<ShaderResourceSet> OpenGLGraphicsDevice::CreateShaderResourceSet(
        const Ref<ShaderResourceSetLayout>& layout)
    {
        return CreateRef<OpenGLShaderResourceSet>(layout);
    }

    Ref<RenderPipeline> OpenGLGraphicsDevice::CreateRenderPipeline(
        const RenderPipelineSpecification& spec)
    {
        return CreateRef<OpenGLRenderPipeline>(spec);
    }

    Ref<RenderCommandBuffer> OpenGLGraphicsDevice::CreateCommandBuffer(const std::string& debugName)
    {
        return CreateRef<OpenGLRenderCommandBuffer>(debugName);
    }

    Ref<SwapChain> OpenGLGraphicsDevice::CreateSwapChain(const SwapChainSpecification& spec)
    {
        return CreateRef<OpenGLSwapChain>(spec);
    }

    BufferAllocation OpenGLGraphicsDevice::AllocateDynamicUniform(uint64_t size)
    {
        return m_DynamicUniformAllocator.Allocate(size);
    }

    BufferAllocation OpenGLGraphicsDevice::AllocateDynamicVertex(uint64_t size, uint64_t alignment)
    {
        return m_DynamicVertexAllocator.Allocate(size, alignment);
    }

    void OpenGLGraphicsDevice::CopyBuffer(
        const Ref<GPUBuffer>& src,
        const Ref<GPUBuffer>& dst,
        uint64_t size,
        uint64_t srcOffset,
        uint64_t dstOffset)
    {
        FW_PROFILE_FUNCTION();

        FW_CORE_ASSERT(
            src && dst, 
            "OpenGLGraphicsDevice::CopyBuffer requires valid src and dst "
            "buffers!");
        FW_CORE_ASSERT(
            HasFlag(src->GetUsage(), BufferUsage::TransferSrc),
            "Source buffer '{0}' missing BufferUsage::TransferSrc!", 
            src->GetDebugName());
        FW_CORE_ASSERT(
            HasFlag(dst->GetUsage(), BufferUsage::TransferDst),
            "Destination buffer '{0}' missing BufferUsage::TransferDst!", 
            dst->GetDebugName());
        FW_CORE_ASSERT(
            srcOffset + size <= src->GetSize() && 
            dstOffset + size <= dst->GetSize(),
            "OpenGLGraphicsDevice::CopyBuffer out of bounds!");

        auto glSrc = std::static_pointer_cast<OpenGLGPUBuffer>(src);
        auto glDst = std::static_pointer_cast<OpenGLGPUBuffer>(dst);

        glCopyNamedBufferSubData(
            glSrc->GetRendererID(),
            glDst->GetRendererID(),
            static_cast<GLintptr>(srcOffset),
            static_cast<GLintptr>(dstOffset),
            static_cast<GLsizeiptr>(size)
        );
    }

    void OpenGLGraphicsDevice::Submit(const Ref<RenderCommandBuffer>& commandBuffer, QueueType /*queue*/)
    {
        FW_PROFILE_FUNCTION();

        // OpenGL executes commands on the single active context thread.
        // Call your RenderCommandBuffer's execution method here (e.g., commandBuffer->Execute();)
        FW_CORE_ASSERT(commandBuffer != nullptr, "Cannot submit null RenderCommandBuffer!");
        commandBuffer->Execute();
    }
}