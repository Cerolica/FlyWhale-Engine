#include "fwpch.h"
#include "EditorWorkspace.h"

namespace FlyWhale
{

    void EditorWorkspace::Build(EditorContext& context, 
                                const Ref<Framebuffer>& sceneFramebuffer,
                                uint32_t width,
                                uint32_t height)
    {
        m_Context = &context;
        m_Canvas = CreateRef<UI2::Canvas>(width, height);

        auto editorRoot = CreateRef<UI2::Widget>("EditorRoot", m_Canvas.get());
        editorRoot->SetAnchor(UI2::AnchorPreset::Stretch); 

        auto mainSplit = CreateRef<UI2::SplitContainer>("SidebarViewportSplit", m_Canvas.get());
        mainSplit->SetAnchor(UI2::AnchorPreset::Stretch);
        //mainSplit->Vertical = false;
        mainSplit->SetSplitOffset(0.25f);
        mainSplit->SetMinimumPaneSizes(200.0f, 120.0f);

        auto sidebar = CreateRef<UI2::Panel>("Sidebar", m_Canvas.get());
        sidebar->SetAnchor(UI2::AnchorPreset::Stretch);

        m_Viewport = CreateRef<UI2::Viewport>("Viewport", m_Canvas.get(), sceneFramebuffer);
        m_Viewport->SetAnchor(UI2::AnchorPreset::Stretch);

        mainSplit->AddChild(sidebar);
        mainSplit->AddChild(m_Viewport);
        editorRoot->AddChild(mainSplit);

        m_Canvas->SetRootWidget(editorRoot);
    }

    void EditorWorkspace::OnResize(uint32_t width, uint32_t height)
    {
        if (m_Canvas)
            m_Canvas->OnResize(width, height);
    }

    void EditorWorkspace::OnUpdate(Timestep ts)
    {
        if (m_Canvas)
            m_Canvas->OnUpdate(ts);
    }

    void EditorWorkspace::OnRender()
    {
        if (m_Canvas)
            m_Canvas->OnRender();
    }

    void EditorWorkspace::OnEvent(Event& e)
    {
        if (m_Canvas)
            m_Canvas->OnEvent(e);
    }

}