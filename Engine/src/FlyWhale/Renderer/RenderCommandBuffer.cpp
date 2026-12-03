#include "fwpch.h"
#include "RenderCommandBuffer.h"

#include "FlyWhale/Renderer/GraphicsDevice.h"

namespace FlyWhale
{
    Ref<RenderCommandBuffer> RenderCommandBuffer::Create(const std::string& debugName)
    {
        return GraphicsDevice::Get().CreateCommandBuffer(debugName);
    }
}