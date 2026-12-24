#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct PSMain_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct PSMain_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment PSMain_out PSMain(PSMain_in in [[stage_in]], texture2d<float> picture [[texture(0)]], texture2d<float> ramp [[texture(1)]], sampler pictureSmplr [[sampler(0)]], sampler rampSmplr [[sampler(1)]])
{
    PSMain_out out = {};
    float3 _31 = ((picture.sample(pictureSmplr, in.in_var_TEXCOORD0).xyz * 255.0) * float3(0.00390625)) + float3(0.001953125);
    out.out_var_SV_Target = float4(ramp.sample(rampSmplr, float2(_31.x, 0.5)).x, ramp.sample(rampSmplr, float2(_31.y, 0.5)).y, ramp.sample(rampSmplr, float2(_31.z, 0.5)).z, 1.0);
    return out;
}

