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
    [[vk::location(0)]] float3 Position : POSITION;
    [[vk::location(1)]] float4 Color : COLOR;
    [[vk::location(2)]] float2 TexCoord : TEXCOORD0;
    [[vk::location(3)]] float TexIndex : TEXINDEX;
    [[vk::location(4)]] float TilingFactor : TILINGFACTOR;
};

struct VertexOutput
{
    float4 Position : SV_Position;
    [[vk::location(0)]] float4 Color : COLOR;
    [[vk::location(1)]] float2 TexCoord : TEXCOORD0;
    [[vk::location(2)]] float TilingFactor : TILINGFACTOR;
    [[vk::location(3)]] nointerpolation float TexIndex : TEXINDEX;
};

[shader("vertex")]
VertexOutput vertexMain(VertexInput input)
{
    VertexOutput output;
    output.Color = input.Color;
    output.TexCoord = input.TexCoord;
    output.TilingFactor = input.TilingFactor;
    output.TexIndex = input.TexIndex;
    output.Position = mul(Camera.u_ViewProjection, float4(input.Position, 1.0));
    return output;
}

float4 SampleTexture(int index, float2 uv)
{
    switch (index)
    {
        case 0: return u_Textures[0].Sample(uv);
        case 1: return u_Textures[1].Sample(uv);
        case 2: return u_Textures[2].Sample(uv);
        case 3: return u_Textures[3].Sample(uv);
        case 4: return u_Textures[4].Sample(uv);
        case 5: return u_Textures[5].Sample(uv);
        case 6: return u_Textures[6].Sample(uv);
        case 7: return u_Textures[7].Sample(uv);
        case 8: return u_Textures[8].Sample(uv);
        case 9: return u_Textures[9].Sample(uv);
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
    float4 texColor = input.Color * SampleTexture(int(input.TexIndex), input.TexCoord * input.TilingFactor);

    if (texColor.a == 0.0)
        discard;

    return texColor;
}