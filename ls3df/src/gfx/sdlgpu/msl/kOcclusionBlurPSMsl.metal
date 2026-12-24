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

struct PSBlur_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct PSBlur_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment PSBlur_out PSBlur(PSBlur_in in [[stage_in]], constant type_OcclusionUniforms& OcclusionUniforms [[buffer(0)]], texture2d<float> depthTexture [[texture(0)]], texture2d<float> occlusionTexture [[texture(1)]], sampler depthTextureSmplr [[sampler(0)]], sampler occlusionTextureSmplr [[sampler(1)]])
{
    PSBlur_out out = {};
    float _43 = OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, in.in_var_TEXCOORD0, level(0.0)).x - OcclusionUniforms.projection.z);
    float _53 = (OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, (in.in_var_TEXCOORD0 + OcclusionUniforms.direction.xy), level(0.0)).x - OcclusionUniforms.projection.z)) - _43;
    float _60 = _43 - (OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, (in.in_var_TEXCOORD0 - OcclusionUniforms.direction.xy), level(0.0)).x - OcclusionUniforms.projection.z));
    float _64 = (abs(_53) < abs(_60)) ? _53 : _60;
    float _66 = (0.0199999995529651641845703125 * _43) + 0.0500000007450580596923828125;
    float _71;
    float _74;
    _71 = 1.0;
    _74 = occlusionTexture.sample(occlusionTextureSmplr, in.in_var_TEXCOORD0, level(0.0)).x;
    for (int _76 = 1; _76 <= 3; )
    {
        float _80 = float(_76);
        float _82 = 1.0 - (_80 * 0.20000000298023223876953125);
        float2 _83 = OcclusionUniforms.direction.xy * _80;
        float2 _84 = in.in_var_TEXCOORD0 + _83;
        float2 _85 = in.in_var_TEXCOORD0 - _83;
        float _91 = _64 * _80;
        float _97 = fast::clamp(1.0 - (abs((OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, _84, level(0.0)).x - OcclusionUniforms.projection.z)) - (_43 + _91)) / _66), 0.0, 1.0);
        float _108 = fast::clamp(1.0 - (abs((OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, _85, level(0.0)).x - OcclusionUniforms.projection.z)) - (_43 - _91)) / _66), 0.0, 1.0);
        _71 += (_82 * (_97 + _108));
        _74 += (((occlusionTexture.sample(occlusionTextureSmplr, _84, level(0.0)).x * _82) * _97) + ((occlusionTexture.sample(occlusionTextureSmplr, _85, level(0.0)).x * _82) * _108));
        _76++;
        continue;
    }
    float _122 = _74 / _71;
    out.out_var_SV_Target = float4(_122, _122, _122, 1.0);
    return out;
}

