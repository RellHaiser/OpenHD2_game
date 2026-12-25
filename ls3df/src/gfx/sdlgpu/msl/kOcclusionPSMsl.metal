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

struct PSOcclusion_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct PSOcclusion_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment PSOcclusion_out PSOcclusion(PSOcclusion_in in [[stage_in]], constant type_OcclusionUniforms& OcclusionUniforms [[buffer(0)]], texture2d<float> depthTexture [[texture(0)]], sampler depthTextureSmplr [[sampler(0)]])
{
    PSOcclusion_out out = {};
    float _388;
    do
    {
        float4 _55 = depthTexture.sample(depthTextureSmplr, in.in_var_TEXCOORD0, level(0.0));
        float _56 = _55.x;
        if (_56 >= 0.999989986419677734375)
        {
            _388 = 1.0;
            break;
        }
        float _65 = OcclusionUniforms.projection.w / (_56 - OcclusionUniforms.projection.z);
        float3 _82 = float3((((2.0 * in.in_var_TEXCOORD0.x) - 1.0) * _65) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * in.in_var_TEXCOORD0.y)) * _65) / OcclusionUniforms.projection.y, _65);
        float2 _90 = float2((OcclusionUniforms.shape.x * OcclusionUniforms.projection.x) / _65, (OcclusionUniforms.shape.x * OcclusionUniforms.projection.y) / _65) * 0.5;
        float _91 = _90.y;
        if ((_91 * OcclusionUniforms.pixel.w) < 2.0)
        {
            _388 = 1.0;
            break;
        }
        float2 _100 = _90 * precise::min(1.0, 1.0 / _91);
        float2 _103 = float2(OcclusionUniforms.pixel.x, 0.0);
        float3 _181;
        do
        {
            float2 _106 = in.in_var_TEXCOORD0 + _103;
            float _111 = OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, _106, level(0.0)).x - OcclusionUniforms.projection.z);
            float _112 = _106.x;
            float _117 = _106.y;
            float3 _123 = float3((((2.0 * _112) - 1.0) * _111) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * _117)) * _111) / OcclusionUniforms.projection.y, _111) - _82;
            float2 _124 = in.in_var_TEXCOORD0 - _103;
            float _129 = OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, _124, level(0.0)).x - OcclusionUniforms.projection.z);
            float _130 = _124.x;
            float _135 = _124.y;
            float3 _141 = _82 - float3((((2.0 * _130) - 1.0) * _129) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * _135)) * _129) / OcclusionUniforms.projection.y, _129);
            bool _146;
            if (_112 >= 0.0)
            {
                _146 = _112 <= 1.0;
            }
            else
            {
                _146 = false;
            }
            bool _150;
            if (_146)
            {
                _150 = _117 >= 0.0;
            }
            else
            {
                _150 = false;
            }
            bool _154;
            if (_150)
            {
                _154 = _117 <= 1.0;
            }
            else
            {
                _154 = false;
            }
            if (!_154)
            {
                _181 = _141;
                break;
            }
            bool _162;
            if (_130 >= 0.0)
            {
                _162 = _130 <= 1.0;
            }
            else
            {
                _162 = false;
            }
            bool _166;
            if (_162)
            {
                _166 = _135 >= 0.0;
            }
            else
            {
                _166 = false;
            }
            bool _170;
            if (_166)
            {
                _170 = _135 <= 1.0;
            }
            else
            {
                _170 = false;
            }
            if (!_170)
            {
                _181 = _123;
                break;
            }
            _181 = select(_141, _123, bool3(abs(_123.z) < abs(_141.z)));
            break;
        } while(false);
        float2 _184 = float2(0.0, OcclusionUniforms.pixel.y);
        float3 _262;
        do
        {
            float2 _187 = in.in_var_TEXCOORD0 + _184;
            float _192 = OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, _187, level(0.0)).x - OcclusionUniforms.projection.z);
            float _193 = _187.x;
            float _198 = _187.y;
            float3 _204 = float3((((2.0 * _193) - 1.0) * _192) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * _198)) * _192) / OcclusionUniforms.projection.y, _192) - _82;
            float2 _205 = in.in_var_TEXCOORD0 - _184;
            float _210 = OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, _205, level(0.0)).x - OcclusionUniforms.projection.z);
            float _211 = _205.x;
            float _216 = _205.y;
            float3 _222 = _82 - float3((((2.0 * _211) - 1.0) * _210) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * _216)) * _210) / OcclusionUniforms.projection.y, _210);
            bool _227;
            if (_193 >= 0.0)
            {
                _227 = _193 <= 1.0;
            }
            else
            {
                _227 = false;
            }
            bool _231;
            if (_227)
            {
                _231 = _198 >= 0.0;
            }
            else
            {
                _231 = false;
            }
            bool _235;
            if (_231)
            {
                _235 = _198 <= 1.0;
            }
            else
            {
                _235 = false;
            }
            if (!_235)
            {
                _262 = _222;
                break;
            }
            bool _243;
            if (_211 >= 0.0)
            {
                _243 = _211 <= 1.0;
            }
            else
            {
                _243 = false;
            }
            bool _247;
            if (_243)
            {
                _247 = _216 >= 0.0;
            }
            else
            {
                _247 = false;
            }
            bool _251;
            if (_247)
            {
                _251 = _216 <= 1.0;
            }
            else
            {
                _251 = false;
            }
            if (!_251)
            {
                _262 = _204;
                break;
            }
            _262 = select(_222, _204, bool3(abs(_204.z) < abs(_222.z)));
            break;
        } while(false);
        float3 _264 = fast::normalize(cross(_181, _262));
        float3 _270;
        if (_264.z > 0.0)
        {
            _270 = -_264;
        }
        else
        {
            _270 = _264;
        }
        float2 _275 = floor(in.in_var_TEXCOORD0 * OcclusionUniforms.pixel.zw);
        float _284 = 6.283185482025146484375 * fract(52.98291778564453125 * fract((_275.x * 0.067110560834407806396484375) + (_275.y * 0.005837149918079376220703125)));
        float _285 = OcclusionUniforms.shape.x * OcclusionUniforms.shape.x;
        float _286 = 0.00200000009499490261077880859375 * _65;
        float _288;
        float _291;
        _288 = 0.0;
        _291 = 0.0;
        float _289;
        float _292;
        for (int _293 = 0; _293 < 16; _288 = _289, _291 = _292, _293++)
        {
            float _299 = float(_293) + 0.5;
            float _302 = _284 + (_299 * 2.74889373779296875);
            float2 _308 = in.in_var_TEXCOORD0 + ((float2(cos(_302), sin(_302)) * _100) * (_299 * 0.0625));
            float _309 = _308.x;
            bool _314;
            if (_309 >= 0.0)
            {
                _314 = _309 <= 1.0;
            }
            else
            {
                _314 = false;
            }
            bool _319;
            if (_314)
            {
                _319 = _308.y >= 0.0;
            }
            else
            {
                _319 = false;
            }
            bool _324;
            if (_319)
            {
                _324 = _308.y <= 1.0;
            }
            else
            {
                _324 = false;
            }
            if (!_324)
            {
                _289 = _288;
                _292 = _291;
                continue;
            }
            float2 _335 = (precise::min(floor(_308 * OcclusionUniforms.pixel.zw), OcclusionUniforms.pixel.zw - float2(1.0)) + float2(0.5)) * OcclusionUniforms.pixel.xy;
            float4 _337 = depthTexture.sample(depthTextureSmplr, _335, level(0.0));
            float _338 = _337.x;
            float _368;
            if (_338 < 0.999989986419677734375)
            {
                float _343 = OcclusionUniforms.projection.w / (_338 - OcclusionUniforms.projection.z);
                float3 _355 = float3((((2.0 * _335.x) - 1.0) * _343) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * _335.y)) * _343) / OcclusionUniforms.projection.y, _343) - _82;
                float _356 = dot(_355, _355);
                float _358 = precise::max(_285 - _356, 0.0);
                _368 = _288 + (((_358 * _358) * _358) * precise::max((dot(_355, _270) - _286) / (_356 + 9.9999997473787516355514526367188e-05), 0.0));
            }
            else
            {
                _368 = _288;
            }
            _289 = _368;
            _292 = _291 + 1.0;
        }
        _388 = mix(precise::max(0.0, 1.0 - ((OcclusionUniforms.shape.y * (OcclusionUniforms.shape.x / (((_285 * _285) * _285) * precise::max(_291, 4.0)))) * _288)), 1.0, fast::clamp((_65 - OcclusionUniforms.shape.z) * OcclusionUniforms.shape.w, 0.0, 1.0));
        break;
    } while(false);
    out.out_var_SV_Target = float4(_388, _388, _388, 1.0);
    return out;
}

