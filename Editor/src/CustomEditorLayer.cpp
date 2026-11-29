#include "CustomEditorLayer.h"
#include "FlyWhale/Asset/EditorAssetManager.h"
#include "FlyWhale/Asset/AssetManager.h"
#include "FlyWhale/Core/VFS.h"

#include <imgui.h>

namespace FlyWhale
    {

    static const uint32_t s_MapWidth = 24;
    static const char* s_MapTiles = "WWWWWWWWWWWWWWWWWWWWWWWW" 
                                    "WWWWWWWDDDDDDWWWWWWWWWWW"
                                    "WWWWWDDDDDDDDDDDWWWWWWWW"
                                    "WWWWDDDDDDDDDDDDDDDWWWWW"
                                    "WWWDDDDDDDDDDDDDDDDDDWWW"
                                    "WWDDDDWWWDDDDDDDDDDDDWWW"
                                    "WDDDDDWWWDDDDDDDDDDDDDWW"
                                    "WWDDDDDDDDDDDDDDDDDDDWWW"
                                    "WWWWDDDDDDDDDDDDDDDDWWWW"
                                    "WWWWWDDDDDDDDDDDDDDWWWWW"
                                    "WWWWWWDDDDDDDDDDDWWWWWWW"
                                    "WWWWWWWDDDDDDDDDWWWWWWWW"
                                    "WWWWWWWWWWDDDDWWWWWWWWWW"
                                    "WWWWWWWWWWWWWWWWWWWWWWWW";

    CustomEditorLayer::CustomEditorLayer()
        : Layer("CustomEditorLayer")
    {

    }

    void CustomEditorLayer::OnAttach() 
    {
        FW_PROFILE_FUNCTION();

        // VFS and AssetManager
        // -------------------------
        VFS::Mount("assets", "assets"); // TODO: set dynamically by Project file
        auto editorAssets = CreateRef<EditorAssetManager>();
        AssetManager::SetActive(editorAssets);

        auto& window = Application::Get().GetWindow();
        window.SetCursor(CursorType::Arrow);

        /*
        m_CheckerboardTexture = Texture2D::Create("assets/textures/Checkerboard.png");
        m_SpriteSheet = Texture2D::Create("assets/game/textures/RPGpack_sheet_2X.png");

        m_TextureStairs = SubTexture2D::CreateFromCoords(m_SpriteSheet, { 0, 11 }, { 128, 128 });
        m_TextureTree = SubTexture2D::CreateFromCoords(m_SpriteSheet, { 2, 1 }, { 128, 128 }, { 1, 2 });
        
        m_MapWidth = s_MapWidth;
        m_MapHeight = strlen(s_MapTiles) / m_MapWidth;
        s_TextureMap['D'] = SubTexture2D::CreateFromCoords(m_SpriteSheet, { 6, 11 }, { 128, 128 });
        s_TextureMap['W'] = SubTexture2D::CreateFromCoords(m_SpriteSheet, { 11, 11 }, { 128, 128 });
        */

        FramebufferSpecification fbSpec;
        fbSpec.Width = 1280;
        fbSpec.Height = 720;
        m_Framebuffer = Framebuffer::Create(fbSpec);

        RenderPassSpecification scenePassSpec;
        scenePassSpec.TargetFramebuffer = m_Framebuffer;
        scenePassSpec.ColorLoadOp       = AttachmentLoadOp::Clear;
        scenePassSpec.ClearColor        = { 0.1f, 0.1f, 0.1f, 1.0f };
        scenePassSpec.DepthLoadOp       = AttachmentLoadOp::Clear;
        m_SceneRenderPass = RenderPass::Create(scenePassSpec);

        // Scene
        // -----
        m_EditorContext.ActiveScene = CreateRef<Scene>();
        m_EditorWorkspace.Build(m_EditorContext, m_Framebuffer, window.GetWidth(), window.GetHeight());

        auto square = m_EditorContext.ActiveScene->CreateEntity("Green Square");
        square.AddComponent<SpriteRendererComponent>(Vector4{0.0f, 1.0f, 0.0f, 1.0f });
        
        m_SquareEntity = square;

        m_CameraEntity = m_EditorContext.ActiveScene->CreateEntity("Camera Entity");
        m_CameraEntity.AddComponent<CameraComponent>();

        m_SecondCamera = m_EditorContext.ActiveScene->CreateEntity("Clip-Space Entity");
        auto& cc = m_SecondCamera.AddComponent<CameraComponent>();
        cc.Primary = false;

        class CameraController : public ScriptableEntity
        {

        public:
            void OnCreate()
            {
                auto& translation = GetComponent<TransformComponent>().Translation;
                translation.x = rand() % 10 - 5.0f;
            }
            
            void OnDestroy()
            {
            }

            void OnUpdate(Timestep ts)
            {
                auto& translation = GetComponent<TransformComponent>().Translation;
                float speed = 5.0f;

                if (Input::IsKeyPressed(Key::A))
                    translation.x -= speed * ts;
                if (Input::IsKeyPressed(Key::D))
                    translation.x += speed * ts;
                if (Input::IsKeyPressed(Key::W))
                    translation.y += speed * ts;
                if (Input::IsKeyPressed(Key::S))
                    translation.y -= speed * ts;
            }
        };

        m_CameraEntity.AddComponent<NativeScriptComponent>().Bind<CameraController>();
        m_SecondCamera.AddComponent<NativeScriptComponent>().Bind<CameraController>();

        // Ensure camera projection is valid on Frame 1
        m_EditorContext.ActiveScene->OnViewportResize(fbSpec.Width, fbSpec.Height);
        m_SceneHierarchyPanel.SetContext(m_EditorContext.ActiveScene);
    }

    void CustomEditorLayer::OnDetach()
    {
        FW_PROFILE_FUNCTION();
    }

    void CustomEditorLayer::OnUpdate(Timestep ts)
    {
        FW_PROFILE_FUNCTION();

        // Update
        // ------
        
        m_EditorWorkspace.OnUpdate(ts);

        m_ViewportSize     = m_EditorWorkspace.GetViewportSize();
        m_ViewportPosition = m_EditorWorkspace.GetViewportPosition();

        if (m_ViewportSize.x > 0.0f && m_ViewportSize.y > 0.0f)
        {
            const uint32_t width = static_cast<uint32_t>(m_ViewportSize.x);
            const uint32_t height = static_cast<uint32_t>(m_ViewportSize.y);
            const auto& spec = m_Framebuffer->GetSpecification();

            if (spec.Width != width || spec.Height != height)
            {
                m_Framebuffer->Resize(width, height);
                m_EditorContext.ActiveScene->OnViewportResize(width, height);
            }
        }

        m_EditorContext.ActiveScene->OnUpdate(ts);
    }

    void CustomEditorLayer::OnRender(const Ref<RenderCommandBuffer>& commandBuffer)
    {
        FW_PROFILE_FUNCTION();

        Renderer2D::ResetStats();

        const auto& fbSpec = m_Framebuffer->GetSpecification();

        commandBuffer->BeginRenderPass(m_SceneRenderPass);
        commandBuffer->SetViewport(0, 0, fbSpec.Width, fbSpec.Height);

        // Scene submits draw calls into commandBuffer via Renderer2D
        m_EditorContext.ActiveScene->OnRender(commandBuffer);

        commandBuffer->EndRenderPass();
    }

    void CustomEditorLayer::OnRenderUI(const Ref<RenderCommandBuffer>& commandBuffer)
    {
        FW_PROFILE_FUNCTION();

        m_EditorWorkspace.OnRender(commandBuffer);
    }

    void CustomEditorLayer::OnEvent(Event& e)
    {
        EventDispatcher dispatcher(e);
        dispatcher.Dispatch<WindowResizeEvent>([this](WindowResizeEvent& e)
        {
            m_EditorWorkspace.OnResize(e.GetWidth(), e.GetHeight());

            return false;
        });

    
        m_EditorWorkspace.OnEvent(e);
        
    }
}