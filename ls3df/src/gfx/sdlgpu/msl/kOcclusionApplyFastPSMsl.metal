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

struct PSApplyFast_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct PSApplyFast_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment PSApplyFast_out PSApplyFast(PSApplyFast_in in [[stage_in]], constant type_OcclusionUniforms& OcclusionUniforms [[buffer(0)]], texture2d<float> depthTexture [[texture(0)]], texture2d<float> occlusionTexture [[texture(1)]], texture2d<float> smallDepthTexture [[texture(2)]], sampler depthTextureSmplr [[sampler(0)]], sampler occlusionTextureSmplr [[sampler(1)]], sampler smallDepthTextureSmplr [[sampler(2)]])
{
    PSApplyFast_out out = {};
    float _50 = OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, in.in_var_TEXCOORD0, level(0.0)).x - OcclusionUniforms.projection.z);
    float2 _56 = floor(in.in_var_TEXCOORD0 * OcclusionUniforms.pixel.zw) * 0.5;
    float2 _57 = floor(_56);
    float2 _58 = _56 - _57;
    float _60 = (0.0199999995529651641845703125 * _50) + 0.0500000007450580596923828125;
    float _65;
    float _67;
    float _69;
    _65 = 0.0;
    _67 = 1.0;
    _69 = 0.0;
    float _63;
    float _66;
    float _68;
    float _70;
    float _62 = 1000000015047466219876688855040.0;
    int _71 = 0;
    for (; _71 < 4; _62 = _63, _65 = _66, _67 = _68, _69 = _70, _71++)
    {
        bool _80;
        if (_71 != 1)
        {
            _80 = _71 == 3;
        }
        else
        {
            _80 = true;
        }
        float2 _84 = float2(float(_80), float(_71 >= 2));
        float2 _93 = (precise::min(_57 + _84, OcclusionUniforms.direction.zw - float2(1.0)) + float2(0.5)) / OcclusionUniforms.direction.zw;
        float4 _94 = occlusionTexture.sample(occlusionTextureSmplr, _93, level(0.0));
        float _95 = _94.x;
        float _102 = abs((OcclusionUniforms.projection.w / (smallDepthTexture.sample(smallDepthTextureSmplr, _93, level(0.0)).x - OcclusionUniforms.projection.z)) - _50);
        float2 _104 = mix(float2(1.0) - _58, _58, _84);
        float _111 = (_104.x * _104.y) * fast::clamp(1.0 - (_102 / _60), 0.0, 1.0);
        _66 = _65 + (_95 * _111);
        _70 = _69 + _111;
        bool _113 = _102 < _62;
        _63 = _113 ? _102 : _62;
        _68 = _113 ? _95 : _67;
    }
    float _119;
    if (_69 > 0.00999999977648258209228515625)
    {
        _119 = _65 / _69;
    }
    else
    {
        _119 = _67;
    }
    out.out_var_SV_Target = float4(_119, _119, _119, 1.0);
    return out;
}

