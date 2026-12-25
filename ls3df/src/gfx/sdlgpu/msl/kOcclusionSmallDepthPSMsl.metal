#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_OcclusionUniforms
{
    float4 projection;
    float4 shape;
    float4 pixel;
    float4 direction;
};

struct PSSmallDepth_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct PSSmallDepth_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment PSSmallDepth_out PSSmallDepth(PSSmallDepth_in in [[stage_in]], constant type_OcclusionUniforms& OcclusionUniforms [[buffer(0)]], texture2d<float> depthTexture [[texture(0)]], sampler depthTextureSmplr [[sampler(0)]])
{
    PSSmallDepth_out out = {};
    out.out_var_SV_Target = float4(depthTexture.sample(depthTextureSmplr, (((floor(in.in_var_TEXCOORD0 * OcclusionUniforms.direction.zw) * 2.0) + float2(0.5)) * OcclusionUniforms.pixel.xy), level(0.0)).x, 0.0, 0.0, 1.0);
    return out;
}

