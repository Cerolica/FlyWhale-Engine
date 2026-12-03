#include "fwpch.h"
#include "GraphicsDevice.h"

#include "Platform/OpenGL/OpenGLGraphicsDevice.h"
// #include "Platform/Vulkan/VulkanGraphicsDevice.h"
// #include "Platform/DX12/DX12GraphicsDevice.h"

namespace FlyWhale
{

    GraphicsDevice* GraphicsDevice::s_Instance = nullptr;

    // ------------------------------------------------------------------------
    // DeferredDeletionQueue
    // ------------------------------------------------------------------------
    void DeferredDeletionQueue::Init(uint32_t framesInFlight)
    {
        std::scoped_lock lock(m_Mutex);
        m_DeletionQueues.clear();
        m_DeletionQueues.resize(std::max(framesInFlight, 1u));
    }

    void DeferredDeletionQueue::Shutdown()
    {
        FlushAll();
        std::scoped_lock lock(m_Mutex);
        m_DeletionQueues.clear();
    }

    void DeferredDeletionQueue::Enqueue(uint32_t currentFrameIndex, std::function<void()>&& deleteFunc)
    {
        if (!deleteFunc)
            return;

        std::scoped_lock lock(m_Mutex);
        if (m_DeletionQueues.empty())
        {
            // Device already shutting down; execute immediately
            deleteFunc();
            return;
        }

        const uint32_t slot = currentFrameIndex % static_cast<uint32_t>(m_DeletionQueues.size());
        m_DeletionQueues[slot].push_back(std::move(deleteFunc));
    }

    void DeferredDeletionQueue::FlushFrame(uint32_t frameIndex)
    {
        std::vector<std::function<void()>> toExecute;
        {
            std::scoped_lock lock(m_Mutex);
            if (m_DeletionQueues.empty())
                return;

            const uint32_t slot = frameIndex % static_cast<uint32_t>(m_DeletionQueues.size());
            toExecute.swap(m_DeletionQueues[slot]);
        }

        // Execute outside the lock so nested resource releases cannot deadlock
        for (auto& fn : toExecute)
            fn();
    }

    void DeferredDeletionQueue::FlushAll()
    {
        std::vector<std::vector<std::function<void()>>> allQueues;
        {
            std::scoped_lock lock(m_Mutex);
            allQueues.swap(m_DeletionQueues);
            m_DeletionQueues.resize(allQueues.size());
        }

        for (auto& queue : allQueues)
        {
            for (auto& fn : queue)
                fn();
        }
    }

    // ------------------------------------------------------------------
    // GraphicsDevice
    // ------------------------------------------------------------------
    GraphicsDevice::~GraphicsDevice()
    {
        if (s_Instance == this)
            s_Instance = nullptr;
    }

    void GraphicsDevice::SubmitResourceFree(std::function<void()>&& deleteFunc)
    {
        m_DeletionQueue.Enqueue(GetCurrentFrameIndex(), std::move(deleteFunc));
    }

    Scope<GraphicsDevice> GraphicsDevice::Create(const GraphicsDeviceSpecification& spec)
    {
        FW_CORE_ASSERT(s_Instance == nullptr, "GraphicsDevice already exists!");

        Scope<GraphicsDevice> device = nullptr;
        switch (spec.API)
        {
            case RendererAPI::API::None:
                FW_CORE_ASSERT(false, "RendererAPI::None is currently not supported!");
                return nullptr;

            case RendererAPI::API::OpenGL:
                device = CreateScope<OpenGLGraphicsDevice>(spec);
                break;

            // case RendererAPI::API::Vulkan:
            //     device = CreateScope<VulkanGraphicsDevice>(spec);
            //     break;

            default:
                FW_CORE_ASSERT(false, "Unknown RendererAPI!");
                return nullptr;
        }

        s_Instance = device.get();
        return device;
    }

    void GraphicsDevice::SetActive(GraphicsDevice* device)
    {
        s_Instance = device;
    }

    GraphicsDevice& GraphicsDevice::Get()
    {
        FW_CORE_ASSERT(s_Instance != nullptr, "GraphicsDevice has not been initialized!");
        return *s_Instance;
    }

    bool GraphicsDevice::IsInitialized()
    {
        return s_Instance != nullptr;
    }
}