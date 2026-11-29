#pragma once
#include <FlyWhale.h>

#include "Panels/SceneHierarchyPanel.h"
#include "EditorWorkspace.h"
#include "FlyWhale/Renderer/RenderPass.h"

namespace FlyWhale
{

    class CustomEditorLayer : public Layer
    {
        public:
        CustomEditorLayer();
        virtual ~CustomEditorLayer() = default;

        virtual void OnAttach() override;
        virtual void OnDetach() override;

        virtual void OnUpdate(Timestep ts) override;
        virtual void OnRender(const Ref<RenderCommandBuffer>& commandBuffer) override;
        virtual void OnRenderUI(const Ref<RenderCommandBuffer>& commandBuffer) override;
        virtual void OnEvent(Event& e) override;
    
    private:
        EditorContext m_EditorContext;
        EditorWorkspace m_EditorWorkspace;

        Ref<RenderPass> m_SceneRenderPass;

        // Temp
        Ref<Shader> m_FlatColorShader;

        Ref<Texture2D> m_CheckerboardTexture;
        Ref<Texture2D> m_SpriteSheet;
        Ref<SubTexture2D> m_TextureStairs;
        Ref<SubTexture2D> m_TextureBarrel;
        Ref<SubTexture2D> m_TextureTree;

        Ref<Framebuffer> m_Framebuffer;

        Entity m_SquareEntity;
        Entity m_CameraEntity;
        Entity m_SecondCamera;

        bool m_PrimaryCamera = true;

        bool m_ViewportFocused = false;
        bool m_ViewportHovered = false;
        Vector2 m_ViewportSize = { 0.0f, 0.0f };
        Vector2 m_ViewportPosition = { 0.0f, 0.0f };

        Vector4 m_SquareColor = { 0.2f, 0.3f, 0.8f, 1.0f };

        uint32_t m_MapWidth, m_MapHeight;
        std::unordered_map<char, Ref<SubTexture2D>> s_TextureMap;

        // Panels
        SceneHierarchyPanel m_SceneHierarchyPanel;
    };
}