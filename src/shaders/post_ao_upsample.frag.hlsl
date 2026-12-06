// post_ao_upsample.frag.hlsl — post_ao_blur.frag's half-resolution occlusion at the scene's resolution. Each pixel
// takes its four nearest occlusion texels, weighed bilinearly and by how near the depth each was marched from lies to
// the pixel's own, so across an edge (a boot over the ground) each side keeps its own value instead of a halo of the
// other's. "Near" allows for the surface's own slope: distant ground, whose depth changes fast down the screen, still
// blends bilinearly.
// AmbientOcclusion mirrors mu::SdlGpuAmbientOcclusionUniform (only some of it is read here).
Texture2D depthTexture : register(t0, space2);
SamplerState depthSampler : register(s0, space2);         // point
Texture2D occlusionTexture : register(t1, space2);
SamplerState occlusionSampler : register(s1, space2);     // point
cbuffer AmbientOcclusion : register(b0, space3)
{
    float4x4 projection;
    float4x4 inverseProjection;
    float2 depthTexelSize;
    float radius;
    float padding;
};
struct FSInput
{
    float4 pos : SV_Position;
    float2 uv : TEXCOORD0;
};

// How far in front of the camera the depth at `uv` lies.
float ViewDistance(float2 uv)
{
    const float depth = depthTexture.SampleLevel(depthSampler, uv, 0).r;
    const float4 view = mul(inverseProjection, float4(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, depth, 1.0));
    return -view.z / view.w;
}

float4 main(FSInput input) : SV_Target
{
    const float here = ViewDistance(input.uv);
    const float2 occlusionTexelSize = depthTexelSize * 2.0;
    const float2 texel = input.uv / occlusionTexelSize - 0.5;
    const float2 corner = floor(texel);
    const float2 along = texel - corner;
    float4 values[4];
    float theres[4];
    float bilinears[4];
    float4 blended = float4(0.0, 0.0, 0.0, 0.0);
    float furthest = 0.0;
    [unroll]
    for (int i = 0; i < 4; ++i)
    {
        const float2 step = float2(i & 1, i >> 1);
        const float2 at = (corner + step + 0.5) * occlusionTexelSize;
        values[i] = occlusionTexture.SampleLevel(occlusionSampler, at, 0);
        // The depth texel post_ao.frag's ViewPositionAt marched that occlusion texel from.
        theres[i] = ViewDistance((floor(at / depthTexelSize + 0.25) + 0.5) * depthTexelSize);
        bilinears[i] = lerp(1.0 - along.x, along.x, step.x) * lerp(1.0 - along.y, along.y, step.y);
        blended += values[i] * bilinears[i];
        furthest = max(furthest, abs(theres[i] - here));
    }
    // All four on the pixel's own surface, as almost everywhere: a plain bilinear blend.
    if (furthest <= 0.01 * here)
        return blended;
    // Near an edge: how fast the surface's depth changes per scene pixel, from the nearer neighbour on each axis (the
    // edge itself doesn't count); an occlusion texel's depth is up to two pixels away.
    const float2 dx = float2(depthTexelSize.x, 0.0);
    const float2 dy = float2(0.0, depthTexelSize.y);
    const float slope = max(min(abs(ViewDistance(input.uv + dx) - here), abs(ViewDistance(input.uv - dx) - here)),
                            min(abs(ViewDistance(input.uv + dy) - here), abs(ViewDistance(input.uv - dy) - here)));
    const float tolerance = max(0.01 * here, 3.0 * slope);
    float4 sum = float4(0.0, 0.0, 0.0, 0.0);
    float weightSum = 0.0;
    [unroll]
    for (int j = 0; j < 4; ++j)
    {
        const float off = abs(theres[j] - here) / max(tolerance, 1e-3);
        const float weight = bilinears[j] / (1.0 + off * off) + 1e-4;
        sum += values[j] * weight;
        weightSum += weight;
    }
    return sum / weightSum;
}
