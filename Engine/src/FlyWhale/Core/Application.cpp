#include "fwpch.h"
#include "Application.h"

#include "FlyWhale/Renderer/Renderer.h"

#include "Input.h"
#include "VFS.h"

#include <GLFW/glfw3.h>

namespace FlyWhale 
{

#define BIND_EVENT_FN(x) std::bind(&Application::x, this, std::placeholders::_1)

    Application* Application::s_Instance = nullptr;

    Application::Application(const std::string& name) 
    {
        FW_PROFILE_FUNCTION();

        FW_CORE_ASSERT(!s_Instance, "Application already exists!");
        s_Instance = this;
        s_Instance->m_UIMode = UIMode::CustomEditor;

        // Engine-wide VFS init (shared across all windows and layers)
        VFS::Init();
        VFS::Mount("engine", "assets");

        m_Window = Window::Create(WindowProps(name));
        m_Window->SetEventCallback(BIND_EVENT_FN(OnEvent));
        //m_Window->SetVSync(false);

        RendererConfig rendererConfig;
        rendererConfig.NativeWindowHandle = m_Window->GetNativeWindow();
        rendererConfig.WindowWidth = m_Window->GetWidth();
        rendererConfig.WindowHeight = m_Window->GetHeight();
        rendererConfig.VSync = true;
        rendererConfig.FramesInFlight = 3;
        Renderer::Init(rendererConfig);

        if (m_UIMode == UIMode::ImGuiEditor)
        {
            m_ImGuiLayer = new ImGuiLayer();
            PushOverlay(m_ImGuiLayer);
        }
    }

    Application::~Application() 
    {
        FW_PROFILE_FUNCTION();

        Renderer::Shutdown();
        VFS::Shutdown();
    }

    void Application::PushLayer(Layer* layer) 
    {
        FW_PROFILE_FUNCTION();

        m_LayerStack.PushLayer(layer);
        layer->OnAttach();
    }

    void Application::PushOverlay(Layer* layer)
    {
        FW_PROFILE_FUNCTION();

        m_LayerStack.PushOverlay(layer);
        layer->OnAttach();
    }

    void Application::Close()
    {
        m_Running = false;
    }

    void Application::OnEvent(Event& e)
    {
        FW_PROFILE_FUNCTION();

        // Handle engine level event first
        EventDispatcher dispatcher(e);
        dispatcher.Dispatch<WindowCloseEvent>(BIND_EVENT_FN(OnWindowClose));
        dispatcher.Dispatch<WindowResizeEvent>(BIND_EVENT_FN(OnWindowResize));

        // Push event to the LayerStack in reverse
        for (auto it = m_LayerStack.end(); it != m_LayerStack.begin(); )
        {
            // If the previous layer already consumed the event, stop the process
            if (e.Handled) break;

            // Decouple the iterator move from invocation to prevent invalid references
            (*--it)->OnEvent(e);
        }
    }

    void Application::Run() 
    {
        FW_PROFILE_FUNCTION();
        
        while (m_Running)
        {
            FW_PROFILE_SCOPE("Runloop");

            float time = (float)glfwGetTime();
            Timestep timestep = time - m_LastFrameTime;
            m_LastFrameTime = time;

            if (!m_Minimized)
            {
                {
                    FW_PROFILE_SCOPE("LayerStack OnUpdate");

                    for (Layer* layer : m_LayerStack)
                        layer->OnUpdate(timestep);
                }

                if (m_UIMode == UIMode::ImGuiEditor)
                    m_ImGuiLayer->Begin();

                {
                    FW_PROFILE_SCOPE("LayerStack OnImGuiRender");

                    Renderer::BeginFrame();
                    auto cmd = Renderer::GetActiveCommandBuffer();

                    for (Layer* layer : m_LayerStack)
                        layer->OnRender(cmd);

                    for (Layer* layer : m_LayerStack)
                        layer->OnRenderUI(cmd);

                }

                if (m_UIMode == UIMode::ImGuiEditor)
                    m_ImGuiLayer->End();
                
                Renderer::EndFrame();
                Renderer::Present();
            }

            m_Window->OnUpdate();
        }
    }

    bool Application::OnWindowClose(WindowCloseEvent& e)
    {
        m_Running = false;
        return true;
    }

    bool Application::OnWindowResize(WindowResizeEvent& e)
    {
        FW_PROFILE_FUNCTION();

        if (e.GetWidth() == 0 || e.GetHeight() == 0)
        {
            m_Minimized = true;
            return false;
        }

        m_Minimized = false;
        Renderer::OnWindowResize(e.GetWidth(), e.GetHeight());

        return false;
    }
}