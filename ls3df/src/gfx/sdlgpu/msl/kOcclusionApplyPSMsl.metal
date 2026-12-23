#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct PSApply_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct PSApply_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment PSApply_out PSApply(PSApply_in in [[stage_in]], texture2d<float> occlusionTexture [[texture(1)]], sampler occlusionTextureSmplr [[sampler(1)]])
{
    PSApply_out out = {};
    out.out_var_SV_Target = float4(occlusionTexture.sample(occlusionTextureSmplr, in.in_var_TEXCOORD0, level(0.0)).xxx, 1.0);
    return out;
}

