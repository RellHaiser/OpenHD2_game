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

struct PSOcclusionFast_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct PSOcclusionFast_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment PSOcclusionFast_out PSOcclusionFast(PSOcclusionFast_in in [[stage_in]], constant type_OcclusionUniforms& OcclusionUniforms [[buffer(0)]], texture2d<float> depthTexture [[texture(0)]], texture2d<float> smallDepthTexture [[texture(2)]], sampler depthTextureSmplr [[sampler(0)]], sampler smallDepthTextureSmplr [[sampler(2)]])
{
    PSOcclusionFast_out out = {};
    float2 _62 = ((floor(in.in_var_TEXCOORD0 * OcclusionUniforms.direction.zw) * 2.0) + float2(0.5)) * OcclusionUniforms.pixel.xy;
    float _400;
    do
    {
        float4 _66 = depthTexture.sample(depthTextureSmplr, _62, level(0.0));
        float _67 = _66.x;
        if (_67 >= 0.999989986419677734375)
        {
            _400 = 1.0;
            break;
        }
        float _76 = OcclusionUniforms.projection.w / (_67 - OcclusionUniforms.projection.z);
        float3 _91 = float3((((2.0 * _62.x) - 1.0) * _76) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * _62.y)) * _76) / OcclusionUniforms.projection.y, _76);
        float2 _99 = float2((OcclusionUniforms.shape.x * OcclusionUniforms.projection.x) / _76, (OcclusionUniforms.shape.x * OcclusionUniforms.projection.y) / _76) * 0.5;
        float _100 = _99.y;
        if ((_100 * OcclusionUniforms.pixel.w) < 2.0)
        {
            _400 = 1.0;
            break;
        }
        float2 _109 = _99 * precise::min(1.0, 1.0 / _100);
        float2 _112 = float2(OcclusionUniforms.pixel.x, 0.0);
        float3 _190;
        do
        {
            float2 _115 = _62 + _112;
            float _120 = OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, _115, level(0.0)).x - OcclusionUniforms.projection.z);
            float _121 = _115.x;
            float _126 = _115.y;
            float3 _132 = float3((((2.0 * _121) - 1.0) * _120) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * _126)) * _120) / OcclusionUniforms.projection.y, _120) - _91;
            float2 _133 = _62 - _112;
            float _138 = OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, _133, level(0.0)).x - OcclusionUniforms.projection.z);
            float _139 = _133.x;
            float _144 = _133.y;
            float3 _150 = _91 - float3((((2.0 * _139) - 1.0) * _138) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * _144)) * _138) / OcclusionUniforms.projection.y, _138);
            bool _155;
            if (_121 >= 0.0)
            {
                _155 = _121 <= 1.0;
            }
            else
            {
                _155 = false;
            }
            bool _159;
            if (_155)
            {
                _159 = _126 >= 0.0;
            }
            else
            {
                _159 = false;
            }
            bool _163;
            if (_159)
            {
                _163 = _126 <= 1.0;
            }
            else
            {
                _163 = false;
            }
            if (!_163)
            {
                _190 = _150;
                break;
            }
            bool _171;
            if (_139 >= 0.0)
            {
                _171 = _139 <= 1.0;
            }
            else
            {
                _171 = false;
            }
            bool _175;
            if (_171)
            {
                _175 = _144 >= 0.0;
            }
            else
            {
                _175 = false;
            }
            bool _179;
            if (_175)
            {
                _179 = _144 <= 1.0;
            }
            else
            {
                _179 = false;
            }
            if (!_179)
            {
                _190 = _132;
                break;
            }
            _190 = select(_150, _132, bool3(abs(_132.z) < abs(_150.z)));
            break;
        } while(false);
        float2 _193 = float2(0.0, OcclusionUniforms.pixel.y);
        float3 _271;
        do
        {
            float2 _196 = _62 + _193;
            float _201 = OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, _196, level(0.0)).x - OcclusionUniforms.projection.z);
            float _202 = _196.x;
            float _207 = _196.y;
            float3 _213 = float3((((2.0 * _202) - 1.0) * _201) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * _207)) * _201) / OcclusionUniforms.projection.y, _201) - _91;
            float2 _214 = _62 - _193;
            float _219 = OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, _214, level(0.0)).x - OcclusionUniforms.projection.z);
            float _220 = _214.x;
            float _225 = _214.y;
            float3 _231 = _91 - float3((((2.0 * _220) - 1.0) * _219) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * _225)) * _219) / OcclusionUniforms.projection.y, _219);
            bool _236;
            if (_202 >= 0.0)
            {
                _236 = _202 <= 1.0;
            }
            else
            {
                _236 = false;
            }
            bool _240;
            if (_236)
            {
                _240 = _207 >= 0.0;
            }
            else
            {
                _240 = false;
            }
            bool _244;
            if (_240)
            {
                _244 = _207 <= 1.0;
            }
            else
            {
                _244 = false;
            }
            if (!_244)
            {
                _271 = _231;
                break;
            }
            bool _252;
            if (_220 >= 0.0)
            {
                _252 = _220 <= 1.0;
            }
            else
            {
                _252 = false;
            }
            bool _256;
            if (_252)
            {
                _256 = _225 >= 0.0;
            }
            else
            {
                _256 = false;
            }
            bool _260;
            if (_256)
            {
                _260 = _225 <= 1.0;
            }
            else
            {
                _260 = false;
            }
            if (!_260)
            {
                _271 = _213;
                break;
            }
            _271 = select(_231, _213, bool3(abs(_213.z) < abs(_231.z)));
            break;
        } while(false);
        float3 _273 = fast::normalize(cross(_190, _271));
        float3 _279;
        if (_273.z > 0.0)
        {
            _279 = -_273;
        }
        else
        {
            _279 = _273;
        }
        float2 _284 = OcclusionUniforms.direction.zw - float2(1.0);
        float2 _285 = precise::min(floor((_62 * OcclusionUniforms.pixel.zw) * 0.5), _284);
        float _294 = 6.283185482025146484375 * fract(52.98291778564453125 * fract((_285.x * 0.067110560834407806396484375) + (_285.y * 0.005837149918079376220703125)));
        float _295 = OcclusionUniforms.shape.x * OcclusionUniforms.shape.x;
        float _296 = 0.00200000009499490261077880859375 * _76;
        float _298;
        float _301;
        _298 = 0.0;
        _301 = 0.0;
        float _299;
        float _302;
        for (int _303 = 0; _303 < 16; _298 = _299, _301 = _302, _303++)
        {
            float _309 = float(_303) + 0.5;
            float _312 = _294 + (_309 * 2.74889373779296875);
            float2 _318 = _62 + ((float2(cos(_312), sin(_312)) * _109) * (_309 * 0.0625));
            float _319 = _318.x;
            bool _324;
            if (_319 >= 0.0)
            {
                _324 = _319 <= 1.0;
            }
            else
            {
                _324 = false;
            }
            bool _329;
            if (_324)
            {
                _329 = _318.y >= 0.0;
            }
            else
            {
                _329 = false;
            }
            bool _334;
            if (_329)
            {
                _334 = _318.y <= 1.0;
            }
            else
            {
                _334 = false;
            }
            if (!_334)
            {
                _299 = _298;
                _302 = _301;
                continue;
            }
            float2 _342 = precise::min(floor((_318 * OcclusionUniforms.pixel.zw) * 0.5), _284);
            float4 _346 = smallDepthTexture.sample(smallDepthTextureSmplr, ((_342 + float2(0.5)) / OcclusionUniforms.direction.zw), level(0.0));
            float _347 = _346.x;
            float2 _350 = ((_342 * 2.0) + float2(0.5)) * OcclusionUniforms.pixel.xy;
            float _380;
            if (_347 < 0.999989986419677734375)
            {
                float _355 = OcclusionUniforms.projection.w / (_347 - OcclusionUniforms.projection.z);
                float3 _367 = float3((((2.0 * _350.x) - 1.0) * _355) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * _350.y)) * _355) / OcclusionUniforms.projection.y, _355) - _91;
                float _368 = dot(_367, _367);
                float _370 = precise::max(_295 - _368, 0.0);
                _380 = _298 + (((_370 * _370) * _370) * precise::max((dot(_367, _279) - _296) / (_368 + 9.9999997473787516355514526367188e-05), 0.0));
            }
            else
            {
                _380 = _298;
            }
            _299 = _380;
            _302 = _301 + 1.0;
        }
        _400 = mix(precise::max(0.0, 1.0 - ((OcclusionUniforms.shape.y * (OcclusionUniforms.shape.x / (((_295 * _295) * _295) * precise::max(_301, 4.0)))) * _298)), 1.0, fast::clamp((_76 - OcclusionUniforms.shape.z) * OcclusionUniforms.shape.w, 0.0, 1.0));
        break;
    } while(false);
    out.out_var_SV_Target = float4(_400, _400, _400, 1.0);
    return out;
}

