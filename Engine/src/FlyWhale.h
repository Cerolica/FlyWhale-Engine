#pragma once

// For use by FlyWhale applications
#include "FlyWhale/Core/Application.h"
#include "FlyWhale/Core/Layer.h"
#include "FlyWhale/Core/Log.h"

#include "FlyWhale/Core/Timestep.h"

#include "FlyWhale/Core/Input.h"
#include "FlyWhale/Core/KeyCodes.h"
#include "FlyWhale/Core/MouseCodes.h"
#include "FlyWhale/Renderer/OrthographicCameraController.h"

#include "FlyWhale/Events/Event.h"
#include "FlyWhale/Events/ApplicationEvent.h"
#include "FlyWhale/Events/KeyEvent.h"
#include "FlyWhale/Events/MouseEvent.h"

// Custom UI system
// ----------------
#include "FlyWhale/UI/Core/UIWidget.h"

#include "FlyWhale/UI/Core/UICanvas.h"
#include "FlyWhale/UI/Layout/UIAnchor.h"
#include "FlyWhale/UI/Widgets/UIButton.h"

#include "FlyWhale/UI/Widgets/UIContainer.h"
#include "FlyWhale/UI/Widgets/UISplitContainer.h"
#include "FlyWhale/UI/Widgets/UIHSplitContainer.h"
#include "FlyWhale/UI/Widgets/UIVSplitContainer.h"
#include "FlyWhale/UI/Widgets/UILabel.h"
#include "FlyWhale/UI/Widgets/UIPanel.h"
#include "FlyWhale/UI/Widgets/UIViewport.h"

#include "FlyWhale/UI2/Core/UIWidget.h"
#include "FlyWhale/UI2/Core/UICanvas.h"
#include "FlyWhale/UI2/Layout/UIAnchor.h"
#include "FlyWhale/UI2/Systems/UILayoutSystems.h"
#include "FlyWhale/UI2/Systems/UIRenderSystems.h"
#include "FlyWhale/UI2/Widgets/UIContainer.h"
#include "FlyWhale/UI2/Widgets/UIPanel.h"
#include "FlyWhale/UI2/Widgets/UISplitContainer.h"
#include "FlyWhale/UI2/Widgets/UIViewport.h"

#include "FlyWhale/ImGui/ImGuiLayer.h"
#include "FlyWhale/Math/Math.h"
#include "FlyWhale/Scene/Scene.h"
#include "FlyWhale/Scene/Entity.h"
#include "FlyWhale/Scene/ScriptableEntity.h"
#include "FlyWhale/Scene/Components.h"

// ---Renderer---
// --------------
#include "FlyWhale/Renderer/Renderer.h"
#include "FlyWhale/Renderer/Renderer2D.h"
#include "FlyWhale/Renderer/RenderCommand.h"

#include "FlyWhale/Renderer/Buffer.h"
#include "FlyWhale/Renderer/Shader.h"
#include "FlyWhale/Renderer/Framebuffer.h"
#include "FlyWhale/Renderer/Texture.h"
#include "FlyWhale/Renderer/SubTexture2D.h"
#include "FlyWhale/Renderer/VertexArray.h"

#include "FlyWhale/Renderer/Editor2DCamera.h"