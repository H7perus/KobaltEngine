//Completely clanked shader, no shame. This is to get level loading out of the way
//while I learn more about structure building w.r.t. the entity system.

import Engine;

struct PushConstants
{
    DescriptorHandle<ConstantBuffer<FrameData_t>> FrameData; // 0
    uint transformIndex;                                     // 8
    uint padding;
    DescriptorHandle<Sampler2D> albedo;                      // 16
    DescriptorHandle<Sampler2D> lightmap;                    // 24
}

[[vk::push_constant]]
PushConstants pc;

struct VSInput
{
    float3 pos : POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD;
};

struct VSOutput
{
    float4 pos : SV_Position;
    float3 levelPos;
    float3 normal;
    float2 uv;
};

[shader("vertex")]
VSOutput vertMain(VSInput input)
{
    float4x3 transform = (*pc.FrameData).transformBuffer[pc.transformIndex];
    float3 relativePos = mul(float4(input.pos, 1.0), transform);

    VSOutput output;
    output.pos      = mul((*pc.FrameData).ViewPerspectiveTransform, float4(relativePos, 1));
    output.levelPos = input.pos;
    output.normal   = input.normal;
    output.uv       = input.uv;
    return output;
}

float2 GridUV(float3 pos, float3 normal)
{
    float3 n = abs(normal);
    if (n.z >= max(n.x, n.y))
        return pos.xy;
    return n.x > n.y ? float2(pos.y, -pos.z) : float2(pos.x, -pos.z);
}

[shader("fragment")]
float4 fragMain(VSOutput input) : SV_Target
{
    float3 light  = pc.lightmap.Sample(input.uv).rgb;
    float3 albedo = pc.albedo.Sample(GridUV(input.levelPos, input.normal)).rgb;
    return float4(albedo * light, 1);
}