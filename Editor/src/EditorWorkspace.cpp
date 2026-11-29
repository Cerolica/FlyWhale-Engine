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
        m_Canvas = CreateRef<UI::Canvas>(width, height);

        auto editorRoot = CreateRef<UI::Widget>("EditorRoot", m_Canvas.get());
        editorRoot->SetAnchor(UI::AnchorPreset::Stretch); 

        auto mainSplit = CreateRef<UI::SplitContainer>("SidebarViewportSplit", m_Canvas.get());
        editorRoot->AddChild(mainSplit);
        mainSplit->SetAnchor(UI::AnchorPreset::Stretch);
        mainSplit->SetResizeable(true);
        mainSplit->SetSplitOffset(0.25f);
        mainSplit->SetMinimumPaneSizes(128.0f, 128.0f);

        auto sidebar = CreateRef<UI::Panel>("Sidebar", m_Canvas.get());
        mainSplit->AddChild(sidebar);
        sidebar->SetAnchor(UI::AnchorPreset::Stretch);

        auto secondSplit = CreateRef<UI::SplitContainer>("SecondViewportSplit", m_Canvas.get());
        mainSplit->AddChild(secondSplit);
        secondSplit->SetAnchor(UI::AnchorPreset::Stretch);
        secondSplit->SetResizeable(true);
        secondSplit->SetSplitOffset(0.75f);
        secondSplit->SetMinimumPaneSizes(128.0f, 128.0f);

        m_Viewport = CreateRef<UI::Viewport>("Viewport", m_Canvas.get(), sceneFramebuffer);
        secondSplit->AddChild(m_Viewport);
        m_Viewport->SetAnchor(UI::AnchorPreset::Stretch);

        auto inspectorBar = CreateRef<UI::Panel>("Inspector", m_Canvas.get());
        secondSplit->AddChild(inspectorBar);
        inspectorBar->SetAnchor(UI::AnchorPreset::Stretch);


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

    void EditorWorkspace::OnRender(const Ref<RenderCommandBuffer>& cmd)
    {
        if (m_Canvas)
            m_Canvas->OnRender(cmd);
    }

    void EditorWorkspace::OnEvent(Event& e)
    {
        if (m_Canvas)
            m_Canvas->OnEvent(e);
    }

}