#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "FlyWhale/Core/Core.h"
#include "FlyWhale/Renderer/Shader.h"
#include "FlyWhale/Renderer/Buffer.h"
#include "FlyWhale/Renderer/GPUBuffer.h"
#include "FlyWhale/Renderer/RenderPass.h"

namespace FlyWhale
{

    struct MeshGeometry
    {
        Ref<VertexBuffer> VBO;
        Ref<IndexBuffer>  IBO;
        uint32_t          IndexCount = 0;
        IndexType         IdxType    = IndexType::UInt32;
    };

    enum class PrimitiveTopology : uint8_t
    {
        Triangles = 0,
        TriangleStrip,
        Lines,
        LineStrip,
        Points
    };

    enum class VertexFormat : uint8_t
    {
        None = 0,
        Float,
        Float2,
        Float3,
        Float4,
        Int,
        Int2,
        Int3,
        Int4,
        UInt,
        UInt2,
        UInt3,
        UInt4,
        UNorm8x4, // 4 packed unsigned bytes normalized to [0.0, 1.0] (ideal for RGBA8 vertex colors)
        SNorm8x4  // 4 packed signed bytes normalized to [-1.0, 1.0] (ideal for compressed normals/tangents)
    };

    constexpr uint32_t GetVertexFormatSize(VertexFormat format)
    {
        switch (format)
        {
            case VertexFormat::Float:
            case VertexFormat::Int:
            case VertexFormat::UInt:
            case VertexFormat::UNorm8x4:
            case VertexFormat::SNorm8x4: return 4;
            case VertexFormat::Float2:
            case VertexFormat::Int2:
            case VertexFormat::UInt2:    return 8;
            case VertexFormat::Float3:
            case VertexFormat::Int3:
            case VertexFormat::UInt3:    return 12;
            case VertexFormat::Float4:
            case VertexFormat::Int4:
            case VertexFormat::UInt4:    return 16;
            case VertexFormat::None:     return 0;
        }
        return 0;
    }

    constexpr bool IsIntegerVertexFormat(VertexFormat format)
    {
        switch (format)
        {
            case VertexFormat::Int:
            case VertexFormat::Int2:
            case VertexFormat::Int3:
            case VertexFormat::Int4:
            case VertexFormat::UInt:
            case VertexFormat::UInt2:
            case VertexFormat::UInt3:
            case VertexFormat::UInt4:
                return true;
            default:
                return false;
        }
    }

    enum class VertexInputRate : uint8_t
    {
        PerVertex = 0,
        PerInstance
    };

    struct VertexInputBinding
    {
        uint32_t        BindingSlot = 0;
        uint32_t        Stride      = 0;
        VertexInputRate InputRate   = VertexInputRate::PerVertex;
    };

    struct VertexInputAttribute
    {
        std::string  Name;
        uint32_t     Location    = 0;
        uint32_t     BindingSlot = 0;
        VertexFormat Format      = VertexFormat::None;
        uint32_t     Offset      = 0;

        VertexInputAttribute() = default;
        VertexInputAttribute(VertexFormat format, std::string name, uint32_t location = 0, uint32_t bindingSlot = 0)
            : Name(std::move(name)), Location(location), BindingSlot(bindingSlot), Format(format) {}
    };

    // Supports both single-stream interleaved layouts (auto-computing offsets
    // & stride) and explicit multi-stream / instanced layouts.
    struct VertexInputLayout
    {
        std::vector<VertexInputBinding>   Bindings;
        std::vector<VertexInputAttribute> Attributes;

        VertexInputLayout() = default;

        // Ergonomic single-stream constructor: automatically assigns 
        // sequential Locations, Offsets, and Binding 0 Stride
        VertexInputLayout(
            std::initializer_list<VertexInputAttribute> attributes)
            : Attributes(attributes)
        {
            uint32_t offset   = 0;
            uint32_t location = 0;
            for (auto& attr : Attributes)
            {
                if (attr.Location == 0 && location > 0)
                    attr.Location = location;
                attr.Offset = offset;
                offset     += GetVertexFormatSize(attr.Format);
                location    = attr.Location + 1;
            }
            if (!Attributes.empty())
                Bindings.push_back({ 0, offset, VertexInputRate::PerVertex });
        }

        bool IsEmpty() const { return Attributes.empty(); }
    };

    enum class CullMode : uint8_t
    {
        None = 0,
        Front,
        Back
    };

    enum class FrontFace : uint8_t
    {
        CounterClockwise = 0,
        Clockwise
    };

    enum class PolygonFillMode : uint8_t
    {
        Fill = 0,
        Line,
        Point
    };

    struct RasterizerState
    {
        CullMode        Cull                    = CullMode::Back;
        FrontFace       WindingOrder            = FrontFace::CounterClockwise;
        PolygonFillMode FillMode                = PolygonFillMode::Fill;
        bool            DepthClampEnable        = false;
        bool            DepthBiasEnable         = false;
        float           DepthBiasConstantFactor = 0.0f;
        float           DepthBiasSlopeFactor    = 0.0f;
        float           LineWidth               = 1.0f;
    };

    enum class CompareOp : uint8_t
    {
        Never = 0,
        Less,
        Equal,
        LessOrEqual,
        Greater,
        NotEqual,
        GreaterOrEqual,
        Always
    };

    enum class StencilOp : uint8_t
    {
        Keep = 0,
        Zero,
        Replace,
        IncrementAndClamp,
        DecrementAndClamp,
        Invert,
        IncrementAndWrap,
        DecrementAndWrap
    };

    struct StencilOpState
    {
        StencilOp FailOp      = StencilOp::Keep;
        StencilOp PassOp      = StencilOp::Keep;
        StencilOp DepthFailOp = StencilOp::Keep;
        CompareOp Compare     = CompareOp::Always;
        uint32_t  Reference   = 0;
    };    

    struct DepthStencilState
    {
        bool           DepthTestEnable   = true;
        bool           DepthWriteEnable  = true;
        CompareOp      DepthCompareOp    = CompareOp::Less;
        bool           StencilTestEnable = false;
        uint8_t        StencilReadMask   = 0xFF;
        uint8_t        StencilWriteMask  = 0xFF;
        StencilOpState FrontFace         = {};
        StencilOpState BackFace          = {};
    };

    struct DepthStencilState
    {
        bool           DepthTestEnable   = true;
        bool           DepthWriteEnable  = true;
        CompareOp      DepthCompareOp    = CompareOp::Less;
        bool           StencilTestEnable = false;
        uint8_t        StencilReadMask   = 0xFF;
        uint8_t        StencilWriteMask  = 0xFF;
        StencilOpState FrontFace         = {};
        StencilOpState BackFace          = {};
    };

    enum class BlendFactor : uint8_t
    {
        Zero = 0,
        One,
        SrcColor,
        OneMinusSrcColor,
        DstColor,
        OneMinusDstColor,
        SrcAlpha,
        OneMinusSrcAlpha,
        DstAlpha,
        OneMinusDstAlpha,
        ConstantColor,
        OneMinusConstantColor
    };

    enum class BlendOp : uint8_t
    {
        Add = 0,
        Subtract,
        ReverseSubtract,
        Min,
        Max
    };

    enum class ColorWriteMask : uint8_t
    {
        None  = 0,
        Red   = 1 << 0,
        Green = 1 << 1,
        Blue  = 1 << 2,
        Alpha = 1 << 3,
        All   = Red | Green | Blue | Alpha
    };

    struct AttachmentBlendState
    {
        bool           BlendEnable         = false;
        BlendFactor    SrcColorBlendFactor = BlendFactor::SrcAlpha;
        BlendFactor    DstColorBlendFactor = BlendFactor::OneMinusSrcAlpha;
        BlendOp        ColorBlendOp        = BlendOp::Add;
        BlendFactor    SrcAlphaBlendFactor = BlendFactor::One;
        BlendFactor    DstAlphaBlendFactor = BlendFactor::OneMinusSrcAlpha;
        BlendOp        AlphaBlendOp        = BlendOp::Add;
        ColorWriteMask WriteMask           = ColorWriteMask::All;
    };

    struct BlendState
    {
        static constexpr uint32_t MaxColorAttachments = 8;

        bool IndependentBlendEnable = false;
        std::array<AttachmentBlendState, MaxColorAttachments> Attachments = {};
        float BlendConstants[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

        static BlendState Opaque()
        {
            BlendState state;
            state.Attachments[0].BlendEnable = false;
            return state;
        }

        static BlendState AlphaBlend()
        {
            BlendState state;
            state.Attachments[0].BlendEnable         = true;
            state.Attachments[0].SrcColorBlendFactor = BlendFactor::SrcAlpha;
            state.Attachments[0].DstColorBlendFactor = BlendFactor::OneMinusSrcAlpha;
            state.Attachments[0].ColorBlendOp        = BlendOp::Add;
            state.Attachments[0].SrcAlphaBlendFactor = BlendFactor::One;
            state.Attachments[0].DstAlphaBlendFactor = BlendFactor::OneMinusSrcAlpha;
            state.Attachments[0].AlphaBlendOp        = BlendOp::Add;
            return state;
        }

        static BlendState Additive()
        {
            BlendState state;
            state.Attachments[0].BlendEnable         = true;
            state.Attachments[0].SrcColorBlendFactor = BlendFactor::SrcAlpha;
            state.Attachments[0].DstColorBlendFactor = BlendFactor::One;
            state.Attachments[0].ColorBlendOp        = BlendOp::Add;
            state.Attachments[0].SrcAlphaBlendFactor = BlendFactor::One;
            state.Attachments[0].DstAlphaBlendFactor = BlendFactor::One;
            state.Attachments[0].AlphaBlendOp        = BlendOp::Add;
            return state;
        }
    };

    struct MultisampleState
    {
        uint32_t SampleCount           = 1;
        bool     AlphaToCoverageEnable = false;
    };
    
    struct RenderPipelineSpecification
    {
        Ref<Shader>       Shader;
        VertexInputLayout InputLayout;
        PrimitiveTopology Topology     = PrimitiveTopology::Triangles;
        RasterizerState   Rasterizer   = {};
        DepthStencilState DepthStencil = {};
        BlendState        Blend        = BlendState::Opaque();
        MultisampleState  Multisample  = {};
        Ref<RenderPass>   RenderPass;  // Optional target pass compatibility (required on Vulkan)
        uint32_t          PushConstantSize = 0; // Up to 128 bytes of fast per-draw inline constants
        std::string       DebugName;
    };

    class RenderPipeline
    {
    public:
        virtual ~RenderPipeline() = default;

        virtual const RenderPipelineSpecification& GetSpecification() const = 0;
        virtual void Bind() = 0;

        static Ref<RenderPipeline> Create(const RenderPipelineSpecification& spec);
    };
}