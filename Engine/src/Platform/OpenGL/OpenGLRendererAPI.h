#pragma once

#include "FlyWhale/Renderer/RendererAPI.h"

namespace FlyWhale
{

    class OpenGLRendererAPI : public RendererAPI
    {
    public:
        virtual void Init() override;
        virtual void Shutdown() override;
    };
}