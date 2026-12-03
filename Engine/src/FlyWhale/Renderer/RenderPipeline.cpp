#include "fwpch.h"
#include "RenderPipeline.h"

#include "FlyWhale/Renderer/GraphicsDevice.h"

namespace FlyWhale
{
    Ref<RenderPipeline> RenderPipeline::Create(const RenderPipelineSpecification& spec)
    {
        return GraphicsDevice::Get().CreateRenderPipeline(spec);
    }
}