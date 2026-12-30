#language 2026

import Engine;

#include "ScreenspaceVert.slang"

typedef uint32_t u32;


struct PushConstants
{
    DescriptorHandle<Sampler2D> hdrFramebuffer;
}

[[vk::push_constant]]
PushConstants pc;

float3 PBRNeutral(float3 color)
{
    const float startCompression = 0.8 - 0.04;
    const float desaturation     = 0.15;

    float x      = min(color.r, min(color.g, color.b));
    float offset = x < 0.08 ? x - 6.25 * x * x : 0.04;
    color -= offset;

    float peak = max(color.r, max(color.g, color.b));
    if (peak < startCompression)
        return color;

    const float d       = 1.0 - startCompression;
    float       newPeak = 1.0 - d * d / (peak + d - startCompression);
    color *= newPeak / peak;

    float g = 1.0 - 1.0 / (desaturation * (peak - newPeak) + 1.0);
    return lerp(color, float3(newPeak), g);
}

float3 LinearToSrgb(float3 c)
{
    c = saturate(c);
    return select(c <= 0.0031308, c * 12.92, 1.055 * pow(c, 1.0 / 2.4) - 0.055);
}

[shader("fragment")]
float4 fragMain(VSOutput input)
{
    float3 hdr = pc.hdrFramebuffer.SampleLevel(input.uv, 0).rgb;
    return float4(LinearToSrgb(PBRNeutral(hdr * 0.4)), 1);
}
