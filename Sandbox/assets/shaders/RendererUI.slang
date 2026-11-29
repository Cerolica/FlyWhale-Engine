struct CameraData
{
    float4x4 u_ViewProjection;
};

[[vk::binding(0, 0)]] [[gl::binding(0)]]
ConstantBuffer<CameraData> Camera;

[[vk::binding(0, 2)]] [[gl::binding(0)]]
Sampler2D u_Textures[32];

struct VertexInput
{
    [[vk::location(0)]]  float3 Position        : POSITION;
    [[vk::location(1)]]  float4 Color           : COLOR0;
    [[vk::location(2)]]  float4 BorderColor     : COLOR1;
    [[vk::location(3)]]  float2 TexCoord        : TEXCOORD0;
    [[vk::location(4)]]  float2 LocalPosition   : LOCALPOS;
    [[vk::location(5)]]  float2 Size            : SIZE;
    [[vk::location(6)]]  float4 CornerRadius    : CORNERRADIUS; // (TopRight, BottomRight, TopLeft, BottomLeft)
    [[vk::location(7)]]  float4 ClipRect        : CLIPRECT;     // (minX, minY, maxX, maxY) in screen pixels
    [[vk::location(8)]]  float  BorderThickness : BORDERTHICKNESS;
    [[vk::location(9)]]  float  Softness        : SOFTNESS;
    [[vk::location(10)]] float  TexIndex        : TEXINDEX;
    [[vk::location(11)]] float  RenderMode      : RENDERMODE;   // 0 = SDF Rect/Image, 1 = MSDF Text
};

struct VertexOutput
{
    float4 Position : SV_Position;

    [[vk::location(0)]]  float4 Color           : COLOR0;
    [[vk::location(1)]]  float4 BorderColor     : COLOR1;
    [[vk::location(2)]]  float2 TexCoord        : TEXCOORD0;
    [[vk::location(3)]]  float2 LocalPosition   : LOCALPOS;
    [[vk::location(4)]]  float2 Size            : SIZE;
    [[vk::location(5)]]  float4 CornerRadius    : CORNERRADIUS;
    [[vk::location(6)]]  float4 ClipRect        : CLIPRECT;
    [[vk::location(7)]]  float2 ScreenPos       : SCREENPOS;
    [[vk::location(8)]]  float  BorderThickness : BORDERTHICKNESS;
    [[vk::location(9)]]  float  Softness        : SOFTNESS;
    [[vk::location(10)]] nointerpolation float TexIndex   : TEXINDEX;
    [[vk::location(11)]] nointerpolation float RenderMode : RENDERMODE;
};

[shader("vertex")]
VertexOutput vertexMain(VertexInput input)
{
    VertexOutput output;
    output.Color           = input.Color;
    output.BorderColor     = input.BorderColor;
    output.TexCoord        = input.TexCoord;
    output.LocalPosition   = input.LocalPosition;
    output.Size            = input.Size;
    output.CornerRadius    = input.CornerRadius;
    output.ClipRect        = input.ClipRect;
    output.ScreenPos       = input.Position.xy;
    output.BorderThickness = input.BorderThickness;
    output.Softness        = input.Softness;
    output.TexIndex        = input.TexIndex;
    output.RenderMode      = input.RenderMode;

    output.Position = mul(Camera.u_ViewProjection, float4(input.Position, 1.0));
    return output;
}

// Inigo Quilez's per-corner rounded box SDF
// p: point relative to center, b: half-size, r: (TopRight, BottomRight, TopLeft, BottomLeft)
float sdRoundedBox(float2 p, float2 b, float4 r)
{
    r.xy = (p.x > 0.0) ? r.xy : r.zw;
    r.x = (p.y > 0.0) ? r.y : r.x; // Y-down screen space (Top = -Y, Bottom = +Y)
    float2 q = abs(p) - b + r.x;
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r.x;
}

float4 SampleTexture(int index, float2 uv)
{
    switch (index)
    {
        case 0:  return u_Textures[0].Sample(uv);
        case 1:  return u_Textures[1].Sample(uv);
        case 2:  return u_Textures[2].Sample(uv);
        case 3:  return u_Textures[3].Sample(uv);
        case 4:  return u_Textures[4].Sample(uv);
        case 5:  return u_Textures[5].Sample(uv);
        case 6:  return u_Textures[6].Sample(uv);
        case 7:  return u_Textures[7].Sample(uv);
        case 8:  return u_Textures[8].Sample(uv);
        case 9:  return u_Textures[9].Sample(uv);
        case 10: return u_Textures[10].Sample(uv);
        case 11: return u_Textures[11].Sample(uv);
        case 12: return u_Textures[12].Sample(uv);
        case 13: return u_Textures[13].Sample(uv);
        case 14: return u_Textures[14].Sample(uv);
        case 15: return u_Textures[15].Sample(uv);
        case 16: return u_Textures[16].Sample(uv);
        case 17: return u_Textures[17].Sample(uv);
        case 18: return u_Textures[18].Sample(uv);
        case 19: return u_Textures[19].Sample(uv);
        case 20: return u_Textures[20].Sample(uv);
        case 21: return u_Textures[21].Sample(uv);
        case 22: return u_Textures[22].Sample(uv);
        case 23: return u_Textures[23].Sample(uv);
        case 24: return u_Textures[24].Sample(uv);
        case 25: return u_Textures[25].Sample(uv);
        case 26: return u_Textures[26].Sample(uv);
        case 27: return u_Textures[27].Sample(uv);
        case 28: return u_Textures[28].Sample(uv);
        case 29: return u_Textures[29].Sample(uv);
        case 30: return u_Textures[30].Sample(uv);
        case 31: return u_Textures[31].Sample(uv);
        default: return float4(1.0, 1.0, 1.0, 1.0);
    }
}

[shader("fragment")]
float4 fragmentMain(VertexOutput input) : SV_Target0
{
    // 1. Shader-based Clip Rect (no glScissor state changes)
    if (input.ScreenPos.x < input.ClipRect.x || input.ScreenPos.x > input.ClipRect.z ||
        input.ScreenPos.y < input.ClipRect.y || input.ScreenPos.y > input.ClipRect.w)
    {
        discard;
    }

    float4 texColor = SampleTexture(int(input.TexIndex), input.TexCoord);

    // Future MSDF Text branch
    if (int(input.RenderMode) == 1)
    {
        return input.Color * texColor;
    }

    // 2. Clamp corner radii so they never exceed half of the smallest dimension
    float2 halfSize = input.Size * 0.5;
    float maxRadius = min(halfSize.x, halfSize.y);
    float4 radii = min(input.CornerRadius, float4(maxRadius, maxRadius, maxRadius, maxRadius));

    // 3. Evaluate SDF
    float dist = sdRoundedBox(input.LocalPosition, halfSize, radii);

    // 4. Anti-aliasing / Drop Shadow softness
    float aa = max(input.Softness, 1.0);
    float outerAlpha = 1.0 - smoothstep(-aa * 0.5, aa * 0.5, dist);

    // 5. Fill & Border compositing
    float4 fillColor = input.Color * texColor;
    float4 finalColor = fillColor;

    if (input.BorderThickness > 0.0)
    {
        float borderFactor = smoothstep(-input.BorderThickness - 0.5, -input.BorderThickness + 0.5, dist);
        finalColor = lerp(fillColor, input.BorderColor, borderFactor * input.BorderColor.a);
    }

    finalColor.a *= outerAlpha;

    if (finalColor.a <= 0.001)
        discard;

    return finalColor;
}