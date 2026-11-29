#pragma once

#include <string>
#include "FlyWhale/Core/Core.h"
#include "FlyWhale/Math/Math.h"
#include "FlyWhale/Renderer/Framebuffer.h"

namespace FlyWhale
{

    enum class AttachmentLoadOp
    {
        Load = 0,     // Preserve existing contents of the attachment
        Clear,        // Clear the attachment to the specified clear value
        DontCare      // Contents are undefined (fastest if overwriting every pixel)
    };

    enum class AttachmentStoreOp
    {
        Store = 0,    // Write results back to memory (needed if sampling later or presenting)
        DontCare      // Discard results after pass (e.g., depth buffer not needed post-pass)
    };

    struct RenderPassSpecification
    {
        Ref<Framebuffer> TargetFramebuffer = nullptr;

        // Color attachment operations
        AttachmentLoadOp ColorLoadOp = AttachmentLoadOp::Clear;
        AttachmentStoreOp ColorStoreOp = AttachmentStoreOp::Store;

        // Depth/Stencil attachment operations
        AttachmentLoadOp DepthLoadOp = AttachmentLoadOp::Clear;
        AttachmentStoreOp DepthStoreOp = AttachmentStoreOp::Store;
        
        
        Vector4 ClearColor = { 0.1f, 0.1f, 0.1f, 1.0f };
        float ClearDepth = 1.0f;
        uint32_t ClearStencil = 0;

        std::string DebugName = "RenderPass";

        // If true, automatically sets the viewport and scissor to the target dimensions
        bool AutoSetViewport = true;
    };

    class RenderPass
    {
    public:
        virtual ~RenderPass() = default;

        virtual RenderPassSpecification& GetSpecification() = 0;
        virtual const RenderPassSpecification& GetSpecification() const = 0;

        static Ref<RenderPass> Create(const RenderPassSpecification& spec);
    };
}