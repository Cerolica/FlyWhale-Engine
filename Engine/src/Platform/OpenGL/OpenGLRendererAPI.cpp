#include "fwpch.h"
#include "OpenGLRendererAPI.h"

#include <glad/glad.h>

namespace FlyWhale
{
    
    void OpenGLRendererAPI::Init()
    {
        FW_PROFILE_FUNCTION();

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glEnable(GL_DEPTH_TEST);
    }

    void OpenGLRendererAPI::Shutdown()
    {
    }
}