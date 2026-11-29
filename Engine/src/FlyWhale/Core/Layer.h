#pragma once

#include "FlyWhale/Core/Core.h"
#include "FlyWhale/Events/Event.h"
#include "FlyWhale/Core/Timestep.h"
#include "FlyWhale/Renderer/RenderCommandBuffer.h"

namespace FlyWhale
{

    class Layer
    {
    public:
        Layer(const std::string& name = "Layer");
        virtual ~Layer();

        virtual void OnAttach() {}
        virtual void OnDetach() {}
        virtual void OnUpdate(Timestep ts) {}
        virtual void OnRender(const Ref<RenderCommandBuffer>& commandBuffer) {}
        virtual void OnRenderUI(const Ref<RenderCommandBuffer>& commandBuffer) {}
        virtual void OnEvent(Event& e) {}

        inline const std::string& GetName() const { return m_DebugName; }
    protected:
        std::string m_DebugName;
    };
}