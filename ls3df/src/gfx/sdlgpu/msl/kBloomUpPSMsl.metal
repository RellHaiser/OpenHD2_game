#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_BloomUniforms
{
    float4 size;
    float4 shape;
};

struct PSUp_out
{
    float4 out_var_SV_Target [[color(0)]];
};

fragment PSUp_out PSUp(constant type_BloomUniforms& BloomUniforms [[buffer(0)]], texture2d<float> picture [[texture(0)]], sampler pictureSmplr [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    PSUp_out out = {};
    float2 _35 = gl_FragCoord.xy * BloomUniforms.size.xy;
    float _42 = -BloomUniforms.size.z;
    float _55 = -BloomUniforms.size.w;
    out.out_var_SV_Target = float4((((picture.sample(pictureSmplr, _35, level(0.0)).xyz * 4.0) + ((((picture.sample(pictureSmplr, (_35 + float2(_42, 0.0)), level(0.0)).xyz + picture.sample(pictureSmplr, (_35 + float2(BloomUniforms.size.z, 0.0)), level(0.0)).xyz) + picture.sample(pictureSmplr, (_35 + float2(0.0, _55)), level(0.0)).xyz) + picture.sample(pictureSmplr, (_35 + float2(0.0, BloomUniforms.size.w)), level(0.0)).xyz) * 2.0)) + (((picture.sample(pictureSmplr, (_35 + float2(_42, _55)), level(0.0)).xyz + picture.sample(pictureSmplr, (_35 + float2(BloomUniforms.size.z, _55)), level(0.0)).xyz) + picture.sample(pictureSmplr, (_35 + float2(_42, BloomUniforms.size.w)), level(0.0)).xyz) + picture.sample(pictureSmplr, (_35 + float2(BloomUniforms.size.zw)), level(0.0)).xyz)) * 0.0625, BloomUniforms.shape.w);
    return out;
}

