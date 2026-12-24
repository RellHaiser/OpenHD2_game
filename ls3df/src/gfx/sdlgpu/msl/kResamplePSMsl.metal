#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_ResampleUniforms
{
    float4 source;
    float4 shape;
    float4 look;
};

struct PSMain_out
{
    float4 out_var_SV_Target [[color(0)]];
};

fragment PSMain_out PSMain(constant type_ResampleUniforms& ResampleUniforms [[buffer(0)]], texture2d<float> scene [[texture(0)]], texture2d<float> bloom [[texture(1)]], sampler sceneSmplr [[sampler(0)]], sampler bloomSmplr [[sampler(1)]], float4 gl_FragCoord [[position]])
{
    PSMain_out out = {};
    float4 _384;
    do
    {
        float2 _65;
        float4 _326;
        do
        {
            float2 _64;
            bool _68;
            float4 _108;
            do
            {
                _64 = ResampleUniforms.shape.xy;
                _65 = gl_FragCoord.xy * _64;
                _68 = ResampleUniforms.shape.z == 0.0;
                if (_68)
                {
                    _108 = scene.sample(sceneSmplr, (_65 * ResampleUniforms.source.xy), level(0.0));
                    break;
                }
                float2 _77 = _64 * 0.25;
                float _79 = _77.x;
                float _80 = -_79;
                float _81 = _77.y;
                float _82 = -_81;
                _108 = (((scene.sample(sceneSmplr, ((_65 + float2(_80, _82)) * ResampleUniforms.source.xy), level(0.0)) + scene.sample(sceneSmplr, ((_65 + float2(_79, _82)) * ResampleUniforms.source.xy), level(0.0))) + scene.sample(sceneSmplr, ((_65 + float2(_80, _81)) * ResampleUniforms.source.xy), level(0.0))) + scene.sample(sceneSmplr, ((_65 + _77) * ResampleUniforms.source.xy), level(0.0))) * 0.25;
                break;
            } while(false);
            if (ResampleUniforms.shape.w <= 0.0)
            {
                _326 = _108;
                break;
            }
            float4 _158;
            do
            {
                float2 _118 = (gl_FragCoord.xy + float2(0.0, -1.0)) * _64;
                if (_68)
                {
                    _158 = scene.sample(sceneSmplr, (_118 * ResampleUniforms.source.xy), level(0.0));
                    break;
                }
                float2 _127 = _64 * 0.25;
                float _129 = _127.x;
                float _130 = -_129;
                float _131 = _127.y;
                float _132 = -_131;
                _158 = (((scene.sample(sceneSmplr, ((_118 + float2(_130, _132)) * ResampleUniforms.source.xy), level(0.0)) + scene.sample(sceneSmplr, ((_118 + float2(_129, _132)) * ResampleUniforms.source.xy), level(0.0))) + scene.sample(sceneSmplr, ((_118 + float2(_130, _131)) * ResampleUniforms.source.xy), level(0.0))) + scene.sample(sceneSmplr, ((_118 + _127) * ResampleUniforms.source.xy), level(0.0))) * 0.25;
                break;
            } while(false);
            float4 _203;
            do
            {
                float2 _163 = (gl_FragCoord.xy + float2(0.0, 1.0)) * _64;
                if (_68)
                {
                    _203 = scene.sample(sceneSmplr, (_163 * ResampleUniforms.source.xy), level(0.0));
                    break;
                }
                float2 _172 = _64 * 0.25;
                float _174 = _172.x;
                float _175 = -_174;
                float _176 = _172.y;
                float _177 = -_176;
                _203 = (((scene.sample(sceneSmplr, ((_163 + float2(_175, _177)) * ResampleUniforms.source.xy), level(0.0)) + scene.sample(sceneSmplr, ((_163 + float2(_174, _177)) * ResampleUniforms.source.xy), level(0.0))) + scene.sample(sceneSmplr, ((_163 + float2(_175, _176)) * ResampleUniforms.source.xy), level(0.0))) + scene.sample(sceneSmplr, ((_163 + _172) * ResampleUniforms.source.xy), level(0.0))) * 0.25;
                break;
            } while(false);
            float4 _248;
            do
            {
                float2 _208 = (gl_FragCoord.xy + float2(-1.0, 0.0)) * _64;
                if (_68)
                {
                    _248 = scene.sample(sceneSmplr, (_208 * ResampleUniforms.source.xy), level(0.0));
                    break;
                }
                float2 _217 = _64 * 0.25;
                float _219 = _217.x;
                float _220 = -_219;
                float _221 = _217.y;
                float _222 = -_221;
                _248 = (((scene.sample(sceneSmplr, ((_208 + float2(_220, _222)) * ResampleUniforms.source.xy), level(0.0)) + scene.sample(sceneSmplr, ((_208 + float2(_219, _222)) * ResampleUniforms.source.xy), level(0.0))) + scene.sample(sceneSmplr, ((_208 + float2(_220, _221)) * ResampleUniforms.source.xy), level(0.0))) + scene.sample(sceneSmplr, ((_208 + _217) * ResampleUniforms.source.xy), level(0.0))) * 0.25;
                break;
            } while(false);
            float4 _293;
            do
            {
                float2 _253 = (gl_FragCoord.xy + float2(1.0, 0.0)) * _64;
                if (_68)
                {
                    _293 = scene.sample(sceneSmplr, (_253 * ResampleUniforms.source.xy), level(0.0));
                    break;
                }
                float2 _262 = _64 * 0.25;
                float _264 = _262.x;
                float _265 = -_264;
                float _266 = _262.y;
                float _267 = -_266;
                _293 = (((scene.sample(sceneSmplr, ((_253 + float2(_265, _267)) * ResampleUniforms.source.xy), level(0.0)) + scene.sample(sceneSmplr, ((_253 + float2(_264, _267)) * ResampleUniforms.source.xy), level(0.0))) + scene.sample(sceneSmplr, ((_253 + float2(_265, _266)) * ResampleUniforms.source.xy), level(0.0))) + scene.sample(sceneSmplr, ((_253 + _262) * ResampleUniforms.source.xy), level(0.0))) * 0.25;
                break;
            } while(false);
            float3 _302 = precise::max(_108.xyz, precise::max(precise::max(_158.xyz, _203.xyz), precise::max(_248.xyz, _293.xyz)));
            float3 _311 = sqrt(fast::clamp(precise::min(precise::min(_108.xyz, precise::min(precise::min(_158.xyz, _203.xyz), precise::min(_248.xyz, _293.xyz))), float3(1.0) - _302) / precise::max(_302, float3(0.0009765625)), float3(0.0), float3(1.0))) * ((-1.0) / mix(8.0, 5.0, ResampleUniforms.shape.w));
            _326 = float4(fast::clamp((_108.xyz + ((((_158.xyz + _203.xyz) + _248.xyz) + _293.xyz) * _311)) / (float3(1.0) + (_311 * 4.0)), float3(0.0), float3(1.0)), _108.w);
            break;
        } while(false);
        bool _335;
        if (ResampleUniforms.look.x == 0.0)
        {
            _335 = ResampleUniforms.look.y == 0.0;
        }
        else
        {
            _335 = false;
        }
        if (_335)
        {
            _384 = _326;
            break;
        }
        float3 _356;
        if (ResampleUniforms.look.y > 0.0)
        {
            _356 = _326.xyz + (fast::clamp(bloom.sample(bloomSmplr, (_65 * ResampleUniforms.source.xy), level(0.0)).xyz * ResampleUniforms.look.y, float3(0.0), float3(1.0)) * (float3(1.0) - _326.xyz));
        }
        else
        {
            _356 = _326.xyz;
        }
        float _361 = precise::max(_356.x, precise::max(_356.y, _356.z));
        _384 = float4(fast::clamp((_356 * (1.0 + (((ResampleUniforms.look.x * _361) * (1.0 - _361)) * (_361 - 0.5)))) + float3((fract(52.98291778564453125 * fract(dot(floor(gl_FragCoord.xy), float2(0.067110560834407806396484375, 0.005837149918079376220703125)))) - 0.5) * 0.00384313729591667652130126953125), float3(0.0), float3(1.0)), _326.w);
        break;
    } while(false);
    out.out_var_SV_Target = _384;
    return out;
}

