#include "fwpch.h"
#include "OpenGLRenderPipeline.h"

#include "FlyWhale/Renderer/GraphicsDevice.h"

namespace FlyWhale
{

    namespace
    {
        GLenum PrimitiveTopologyToGL(PrimitiveTopology topology)
        {
            switch (topology)
            {
                case PrimitiveTopology::Triangles:     return GL_TRIANGLES;
                case PrimitiveTopology::TriangleStrip: return GL_TRIANGLE_STRIP;
                case PrimitiveTopology::Lines:         return GL_LINES;
                case PrimitiveTopology::LineStrip:     return GL_LINE_STRIP;
                case PrimitiveTopology::Points:        return GL_POINTS;
            }
            FW_CORE_ASSERT(false, "Unknown PrimitiveTopology");
            return GL_TRIANGLES;
        }

        struct GLVertexFormatInfo
        {
            GLint     ComponentCount;
            GLenum    BaseType;
            GLboolean Normalized;
        };

        GLVertexFormatInfo VertexFormatToGL(VertexFormat format)
        {
            switch (format)
            {
                case VertexFormat::Float:    return { 1, GL_FLOAT,         GL_FALSE };
                case VertexFormat::Float2:   return { 2, GL_FLOAT,         GL_FALSE };
                case VertexFormat::Float3:   return { 3, GL_FLOAT,         GL_FALSE };
                case VertexFormat::Float4:   return { 4, GL_FLOAT,         GL_FALSE };
                case VertexFormat::Int:      return { 1, GL_INT,           GL_FALSE };
                case VertexFormat::Int2:     return { 2, GL_INT,           GL_FALSE };
                case VertexFormat::Int3:     return { 3, GL_INT,           GL_FALSE };
                case VertexFormat::Int4:     return { 4, GL_INT,           GL_FALSE };
                case VertexFormat::UInt:     return { 1, GL_UNSIGNED_INT,  GL_FALSE };
                case VertexFormat::UInt2:    return { 2, GL_UNSIGNED_INT,  GL_FALSE };
                case VertexFormat::UInt3:    return { 3, GL_UNSIGNED_INT,  GL_FALSE };
                case VertexFormat::UInt4:    return { 4, GL_UNSIGNED_INT,  GL_FALSE };
                case VertexFormat::UNorm8x4: return { 4, GL_UNSIGNED_BYTE, GL_TRUE  };
                case VertexFormat::SNorm8x4: return { 4, GL_BYTE,          GL_TRUE  };
                case VertexFormat::None:     break;
            }
            FW_CORE_ASSERT(false, "Unsupported VertexFormat!");
            return { 0, GL_FLOAT, GL_FALSE };
        }

        GLenum PolygonFillModeToGL(PolygonFillMode mode)
        {
            switch (mode)
            {
                case PolygonFillMode::Fill:  return GL_FILL;
                case PolygonFillMode::Line:  return GL_LINE;
                case PolygonFillMode::Point: return GL_POINT;
            }
            return GL_FILL;
        }

        GLenum CompareOpToGL(CompareOp op)
        {
            switch (op)
            {
                case CompareOp::Never:          return GL_NEVER;
                case CompareOp::Less:           return GL_LESS;
                case CompareOp::Equal:          return GL_EQUAL;
                case CompareOp::LessOrEqual:    return GL_LEQUAL;
                case CompareOp::Greater:        return GL_GREATER;
                case CompareOp::NotEqual:       return GL_NOTEQUAL;
                case CompareOp::GreaterOrEqual: return GL_GEQUAL;
                case CompareOp::Always:         return GL_ALWAYS;
            }
            return GL_LESS;
        }

        GLenum StencilOpToGL(StencilOp op)
        {
            switch (op)
            {
                case StencilOp::Keep:              return GL_KEEP;
                case StencilOp::Zero:              return GL_ZERO;
                case StencilOp::Replace:           return GL_REPLACE;
                case StencilOp::IncrementAndClamp: return GL_INCR;
                case StencilOp::DecrementAndClamp: return GL_DECR;
                case StencilOp::Invert:            return GL_INVERT;
                case StencilOp::IncrementAndWrap:  return GL_INCR_WRAP;
                case StencilOp::DecrementAndWrap:  return GL_DECR_WRAP;
            }
            return GL_KEEP;
        }

        GLenum BlendFactorToGL(BlendFactor factor)
        {
            switch (factor)
            {
                case BlendFactor::Zero:                  return GL_ZERO;
                case BlendFactor::One:                   return GL_ONE;
                case BlendFactor::SrcColor:              return GL_SRC_COLOR;
                case BlendFactor::OneMinusSrcColor:      return GL_ONE_MINUS_SRC_COLOR;
                case BlendFactor::DstColor:              return GL_DST_COLOR;
                case BlendFactor::OneMinusDstColor:      return GL_ONE_MINUS_DST_COLOR;
                case BlendFactor::SrcAlpha:              return GL_SRC_ALPHA;
                case BlendFactor::OneMinusSrcAlpha:      return GL_ONE_MINUS_SRC_ALPHA;
                case BlendFactor::DstAlpha:              return GL_DST_ALPHA;
                case BlendFactor::OneMinusDstAlpha:      return GL_ONE_MINUS_DST_ALPHA;
                case BlendFactor::ConstantColor:         return GL_CONSTANT_COLOR;
                case BlendFactor::OneMinusConstantColor: return GL_ONE_MINUS_CONSTANT_COLOR;
            }
            return GL_ONE;
        }

        GLenum BlendOpToGL(BlendOp op)
        {
            switch (op)
            {
                case BlendOp::Add:             return GL_FUNC_ADD;
                case BlendOp::Subtract:        return GL_FUNC_SUBTRACT;
                case BlendOp::ReverseSubtract: return GL_FUNC_REVERSE_SUBTRACT;
                case BlendOp::Min:             return GL_MIN;
                case BlendOp::Max:             return GL_MAX;
            }
            return GL_FUNC_ADD;
        }
    }

    OpenGLRenderPipeline::OpenGLRenderPipeline(const RenderPipelineSpecification& spec)
        : m_Specification(spec)
    {
        FW_PROFILE_FUNCTION();

        FW_CORE_ASSERT(
            m_Specification.Shader != nullptr,
            "OpenGLRenderPipeline '{0}': Shader cannot be null!", 
            m_Specification.DebugName);
        FW_CORE_ASSERT(
            m_Specification.PushConstantSize <= 128,
            "OpenGLRenderPipeline '{0}': PushConstantSize ({1}) "
            "exceeds 128-byte cross-API minimum!",
            m_Specification.DebugName, m_Specification.PushConstantSize);

        m_GLTopology = PrimitiveTopologyToGL(m_Specification.Topology);
        BuildVertexArrayObject();
    }

    OpenGLRenderPipeline::~OpenGLRenderPipeline()
    {
        FW_PROFILE_FUNCTION();

        if (m_VertexArrayID == 0)
            return;
        
        const GLuint vaoID = m_VertexArrayID;
        m_VertexArrayID = 0;

        if (GraphicsDevice::IsInitialized())
        {
            GraphicsDevice::Get().SubmitResourceFree([vaoID]()
            {
                glDeleteVertexArrays(1, &vaoID);
            });
        }
        else
        {
            glDeleteVertexArrays(1, &vaoID);
        }
    }

    void OpenGLRenderPipeline::BuildVertexArrayObject()
    {
        glCreateVertexArrays(1, &m_VertexArrayID);

        if (!m_Specification.DebugName.empty() && glObjectLabel != nullptr)
        {
            glObjectLabel(
                GL_VERTEX_ARRAY,
                m_VertexArrayID,
                static_cast<GLsizei>(m_Specification.DebugName.size()),
                m_Specification.DebugName.c_str()
            );
        }

        const auto& layout = m_Specification.InputLayout;

        // 1. Configure binding slots (stride + per-vertex vs per-instance divisor)
        for (const auto& binding : layout.Bindings)
        {
            m_BindingStrides[binding.BindingSlot] = binding.Stride;
            
            const GLuint divisor = 
                (binding.InputRate == VertexInputRate::PerInstance) ? 1u : 0u;
            glVertexArrayBindingDivisor(m_VertexArrayID, binding.BindingSlot, divisor);
        }

        // 2. Bake attribute formats and slot mappings directly into the VAO via DSA
        for (const auto& attr : layout.Attributes)
        {
            FW_CORE_ASSERT(
                m_BindingStrides.find(attr.BindingSlot) != m_BindingStrides.end(),
                "OpenGLRenderPipeline '{0}': Attribute '{1}' references undeclared "
                "BindingSlot {2}!",
                m_Specification.DebugName, attr.Name, attr.BindingSlot);
            
            const GLVertexFormatInfo fmt = VertexFormatToGL(attr.Format);

            glEnableVertexArrayAttrib(m_VertexArrayID, attr.Location);

            if (IsIntegerVertexFormat(attr.Format))
            {
                glVertexArrayAttribIFormat(
                    m_VertexArrayID,
                    attr.Location,
                    fmt.ComponentCount,
                    fmt.BaseType,
                    attr.Offset
                );
            }
            else
            {
                glVertexArrayAttribFormat(
                    m_VertexArrayID,
                    attr.Location,
                    fmt.ComponentCount,
                    fmt.BaseType,
                    fmt.Normalized,
                    attr.Offset
                );
            }

            glVertexArrayAttribBinding(m_VertexArrayID, attr.Location, attr.BindingSlot);
        }
    }

    uint32_t OpenGLRenderPipeline::GetBindingStride(uint32_t bindingSlot) const
    {
        auto it = m_BindingStrides.find(bindingSlot);
        if (it != m_BindingStrides.end())
            return it->second;

        FW_CORE_ASSERT(
            false,
            "OpenGLRenderPipeline '{0}': Requested stride for unknown BindingSlot {1}!",
            m_Specification.DebugName, bindingSlot);
        return 0;
    }

    void OpenGLRenderPipeline::Bind()
    {
        m_Specification.Shader->Bind();
        glBindVertexArray(m_VertexArrayID);
        ApplyFixedFunctionState();
    }

    void OpenGLRenderPipeline::ApplyFixedFunctionState() const
    {
        // --- 1. Rasterizer State ---
        const auto& rast = m_Specification.Rasterizer;

        if (rast.Cull == CullMode::None)
        {
            glDisable(GL_CULL_FACE);
        }
        else
        {
            glEnable(GL_CULL_FACE);
            glCullFace(rast.Cull == CullMode::Front ? GL_FRONT : GL_BACK);
        }

        glFrontFace(rast.WindingOrder == FrontFace::CounterClockwise ? GL_CCW : GL_CW);
        glPolygonMode(GL_FRONT_AND_BACK, PolygonFillModeToGL(rast.FillMode));

        if (rast.DepthClampEnable)
            glEnable(GL_DEPTH_CLAMP);
        else
            glDisable(GL_DEPTH_CLAMP);
        
        if (rast.DepthBiasEnable)
        {
            glEnable(GL_POLYGON_OFFSET_FILL);
            glPolygonOffset(rast.DepthBiasSlopeFactor, rast.DepthBiasConstantFactor);
        }
        else
            glDisable(GL_POLYGON_OFFSET_FILL);
        
        if (rast.LineWidth != 1.0f)
            glLineWidth(rast.LineWidth);

        // --- 2. Depth & Stencil State ---
        const auto& ds = m_Specification.DepthStencil;

        if (ds.DepthTestEnable)
        {
            glEnable(GL_DEPTH_TEST);
            glDepthFunc(CompareOpToGL(ds.DepthCompareOp));
        }
        else
            glDisable(GL_DEPTH_TEST);
        
        glDepthMask(ds.DepthWriteEnable ? GL_TRUE : GL_FALSE);

        if (ds.StencilTestEnable)
        {
            glEnable(GL_STENCIL_TEST);
            glStencilFuncSeparate(
                GL_FRONT,
                CompareOpToGL(ds.FrontFace.Compare),
                ds.FrontFace.Reference,
                ds.StencilReadMask);
            glStencilOpSeparate(
                GL_FRONT,
                StencilOpToGL(ds.BackFace.FailOp),
                StencilOpToGL(ds.BackFace.DepthFailOp),
                StencilOpToGL(ds.BackFace.PassOp));
            
            glStencilFuncSeparate(
                GL_BACK, 
                CompareOpToGL(ds.BackFace.Compare), 
                ds.BackFace.Reference, 
                ds.StencilReadMask);
            glStencilOpSeparate(
                GL_BACK,
                StencilOpToGL(ds.BackFace.FailOp),
                StencilOpToGL(ds.BackFace.DepthFailOp),
                StencilOpToGL(ds.BackFace.PassOp));
            
            glStencilMask(ds.StencilWriteMask);
        }
        else
            glDisable(GL_STENCIL_TEST);
        

        // --- 3. Color Blend State ---
        const auto& blend = m_Specification.Blend;
        glBlendColor(
            blend.BlendConstants[0],
            blend.BlendConstants[1],
            blend.BlendConstants[2],
            blend.BlendConstants[3]);
        
        if (blend.IndependentBlendEnable)
        {
            for (uint32_t i = 0; i < BlendState::MaxColorAttachments; ++i)
            {
                const auto& att = blend.Attachments[i];
                if (att.BlendEnable)
                {
                    glEnablei(GL_BLEND, i);
                    glBlendFuncSeparatei(
                        i,
                        BlendFactorToGL(att.SrcColorBlendFactor),
                        BlendFactorToGL(att.DstColorBlendFactor),
                        BlendFactorToGL(att.SrcAlphaBlendFactor),
                        BlendFactorToGL(att.DstAlphaBlendFactor));
                    glBlendEquationSeparatei(
                        i,
                        BlendOpToGL(att.ColorBlendOp),
                        BlendOpToGL(att.AlphaBlendOp));
                }
                else
                    glDisablei(GL_BLEND, i);
                
                const uint8_t mask = static_cast<uint8_t>(att.WriteMask);
                glColorMaski(
                    i,
                    (mask & static_cast<uint8_t>(ColorWriteMask::Red))   != 0,
                    (mask & static_cast<uint8_t>(ColorWriteMask::Green)) != 0,
                    (mask & static_cast<uint8_t>(ColorWriteMask::Blue))  != 0,
                    (mask & static_cast<uint8_t>(ColorWriteMask::Alpha)) != 0);
            }
        }
        else
        {
            const auto& att = blend.Attachments[0];
            if (att.BlendEnable)
            {
                glEnable(GL_BLEND);
                glBlendFuncSeparate(
                    BlendFactorToGL(att.SrcColorBlendFactor),
                    BlendFactorToGL(att.DstColorBlendFactor),
                    BlendFactorToGL(att.SrcAlphaBlendFactor),
                    BlendFactorToGL(att.DstAlphaBlendFactor));
                glBlendEquationSeparate(
                    BlendOpToGL(att.ColorBlendOp),
                    BlendOpToGL(att.AlphaBlendOp));
            }
            else
            {
                glDisable(GL_BLEND);
            }

            const uint8_t mask = static_cast<uint8_t>(att.WriteMask);
            glColorMask(
                (mask & static_cast<uint8_t>(ColorWriteMask::Red))   != 0,
                (mask & static_cast<uint8_t>(ColorWriteMask::Green)) != 0,
                (mask & static_cast<uint8_t>(ColorWriteMask::Blue))  != 0,
                (mask & static_cast<uint8_t>(ColorWriteMask::Alpha)) != 0);
        }

        // --- 4. Multisample State ---
        if (m_Specification.Multisample.AlphaToCoverageEnable)
            glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        else
            glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    }

}