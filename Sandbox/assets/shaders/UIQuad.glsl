#type vertex
#version 450 core

layout(location = 0)  in vec3 a_Position;        
layout(location = 1)  in vec4 a_Color;           
layout(location = 2)  in vec4 a_BorderColor;     
layout(location = 3)  in vec2 a_TexCoord;        
layout(location = 4)  in vec2 a_LocalPosition;   
layout(location = 5)  in vec2 a_Size;           
layout(location = 6)  in vec4  a_CornerRadius;   // (TopRight, BottomRight, TopLeft, BottomLeft)
layout(location = 7)  in vec4  a_ClipRect;       // (minX, minY, maxX, maxY) in screen pixels
layout(location = 8)  in float a_BorderThickness;
layout(location = 9)  in float a_Softness;
layout(location = 10) in float a_TexIndex;
layout(location = 11) in float a_RenderMode;     // 0 = SDF Rect/Image, 1 = MSDF Text

layout(std140, binding = 1) uniform Camera
{
    mat4 u_ViewProjection;
};

struct VertexOutput
{
    vec4 Color;
    vec4 BorderColor;
    vec2 TexCoord;
    vec2 LocalPosition;
    vec2 Size;
    vec4 CornerRadius;
    vec4 ClipRect;
    vec2 ScreenPos;
    float BorderThickness;
    float Softness;
};

layout(location = 0)  out VertexOutput Output;
layout(location = 10) out flat float v_TexIndex;
layout(location = 11) out flat float v_RenderMode;

void main()
{
    Output.Color           = a_Color;
    Output.BorderColor     = a_BorderColor;
    Output.TexCoord        = a_TexCoord;
    Output.LocalPosition   = a_LocalPosition;
    Output.Size            = a_Size;
    Output.CornerRadius    = a_CornerRadius;
    Output.ClipRect        = a_ClipRect;
    Output.ScreenPos       = a_Position.xy;
    Output.BorderThickness = a_BorderThickness;
    Output.Softness        = a_Softness;

    v_TexIndex   = a_TexIndex;
    v_RenderMode = a_RenderMode;

    gl_Position = u_ViewProjection * vec4(a_Position, 1.0);
}

#type fragment
#version 450 core

layout(location = 0) out vec4 o_Color;

struct VertexOutput
{
    vec4 Color;
    vec4 BorderColor;
    vec2 TexCoord;
    vec2 LocalPosition;
    vec2 Size;
    vec4 CornerRadius;
    vec4 ClipRect;
    vec2 ScreenPos;
    float BorderThickness;
    float Softness;
};

layout(location = 0)  in VertexOutput Input;
layout(location = 10) in flat float v_TexIndex;
layout(location = 11) in flat float v_RenderMode;

layout(binding = 0) uniform sampler2D u_Textures[32];

// Inigo Quilez's per-corner rounded box SDF
// p: point relative to center, b: half-size, r: (TopRight, BottomRight, TopLeft, BottomLeft)
float sdRoundedBox(vec2 p, vec2 b, vec4 r)
{
    r.xy = (p.x > 0.0) ? r.xy : r.zw;
    r.x  = (p.y > 0.0) ? r.x  : r.y; // Note: assumes Y-down screen space (Top = -Y, Bottom = +Y)
    vec2 q = abs(p) - b + r.x;
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r.x;
}

vec4 SampleTexture(int index, vec2 uv)
{
    switch (index)
    {
        case 0:  return texture(u_Textures[0],  uv);
        case 1:  return texture(u_Textures[1],  uv);
        case 2:  return texture(u_Textures[2],  uv);
        case 3:  return texture(u_Textures[3],  uv);
        case 4:  return texture(u_Textures[4],  uv);
        case 5:  return texture(u_Textures[5],  uv);
        case 6:  return texture(u_Textures[6],  uv);
        case 7:  return texture(u_Textures[7],  uv);
        case 8:  return texture(u_Textures[8],  uv);
        case 9:  return texture(u_Textures[9],  uv);
        case 10: return texture(u_Textures[10], uv);
        case 11: return texture(u_Textures[11], uv);
        case 12: return texture(u_Textures[12], uv);
        case 13: return texture(u_Textures[13], uv);
        case 14: return texture(u_Textures[14], uv);
        case 15: return texture(u_Textures[15], uv);
        case 16: return texture(u_Textures[16], uv);
        case 17: return texture(u_Textures[17], uv);
        case 18: return texture(u_Textures[18], uv);
        case 19: return texture(u_Textures[19], uv);
        case 20: return texture(u_Textures[20], uv);
        case 21: return texture(u_Textures[21], uv);
        case 22: return texture(u_Textures[22], uv);
        case 23: return texture(u_Textures[23], uv);
        case 24: return texture(u_Textures[24], uv);
        case 25: return texture(u_Textures[25], uv);
        case 26: return texture(u_Textures[26], uv);
        case 27: return texture(u_Textures[27], uv);
        case 28: return texture(u_Textures[28], uv);
        case 29: return texture(u_Textures[29], uv);
        case 30: return texture(u_Textures[30], uv);
        case 31: return texture(u_Textures[31], uv);
    }
    return vec4(1.0);
}

void main()
{
    // 1. Shader-based Clip Rect (no glScissor state changes!)
    if (Input.ScreenPos.x < Input.ClipRect.x || Input.ScreenPos.x > Input.ClipRect.z ||
        Input.ScreenPos.y < Input.ClipRect.y || Input.ScreenPos.y > Input.ClipRect.w)
    {
        discard;
    }

    vec4 texColor = SampleTexture(int(v_TexIndex), Input.TexCoord);

    // Future MSDF Text branch
    if (int(v_RenderMode) == 1)
    {
        // MSDF median logic goes here later
        o_Color = Input.Color * texColor;
        return;
    }

    // 2. Clamp corner radii so they never exceed half of the smallest dimension
    vec2 halfSize = Input.Size * 0.5;
    float maxRadius = min(halfSize.x, halfSize.y);
    vec4 radii = min(Input.CornerRadius, vec4(maxRadius));

    // 3. Evaluate SDF
    float dist = sdRoundedBox(Input.LocalPosition, halfSize, radii);

    // 4. Anti-aliasing / Drop Shadow softness
    float aa = max(Input.Softness, 1.0);
    float outerAlpha = 1.0 - smoothstep(-aa * 0.5, aa * 0.5, dist);

    // 5. Fill & Border compositing
    vec4 fillColor = Input.Color * texColor;
    vec4 finalColor = fillColor;

    if (Input.BorderThickness > 0.0)
    {
        // Inner edge of the border sits at -BorderThickness
        float borderFactor = smoothstep(-Input.BorderThickness - 0.5, -Input.BorderThickness + 0.5, dist);
        // Blend border color over fill color
        finalColor = mix(fillColor, Input.BorderColor, borderFactor * Input.BorderColor.a);
    }

    finalColor.a *= outerAlpha;

    if (finalColor.a <= 0.001)
        discard;

    o_Color = finalColor;
}