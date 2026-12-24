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
    float _378;
    do
    {
        float4 _53 = depthTexture.sample(depthTextureSmplr, in.in_var_TEXCOORD0, level(0.0));
        float _54 = _53.x;
        if (_54 >= 0.999989986419677734375)
        {
            _378 = 1.0;
            break;
        }
        float _63 = OcclusionUniforms.projection.w / (_54 - OcclusionUniforms.projection.z);
        float3 _80 = float3((((2.0 * in.in_var_TEXCOORD0.x) - 1.0) * _63) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * in.in_var_TEXCOORD0.y)) * _63) / OcclusionUniforms.projection.y, _63);
        float2 _88 = float2((OcclusionUniforms.shape.x * OcclusionUniforms.projection.x) / _63, (OcclusionUniforms.shape.x * OcclusionUniforms.projection.y) / _63) * 0.5;
        float _89 = _88.y;
        if ((_89 * OcclusionUniforms.pixel.w) < 2.0)
        {
            _378 = 1.0;
            break;
        }
        float2 _98 = _88 * precise::min(1.0, 1.0 / _89);
        float2 _101 = float2(OcclusionUniforms.pixel.x, 0.0);
        float3 _179;
        do
        {
            float2 _104 = in.in_var_TEXCOORD0 + _101;
            float _109 = OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, _104, level(0.0)).x - OcclusionUniforms.projection.z);
            float _110 = _104.x;
            float _115 = _104.y;
            float3 _121 = float3((((2.0 * _110) - 1.0) * _109) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * _115)) * _109) / OcclusionUniforms.projection.y, _109) - _80;
            float2 _122 = in.in_var_TEXCOORD0 - _101;
            float _127 = OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, _122, level(0.0)).x - OcclusionUniforms.projection.z);
            float _128 = _122.x;
            float _133 = _122.y;
            float3 _139 = _80 - float3((((2.0 * _128) - 1.0) * _127) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * _133)) * _127) / OcclusionUniforms.projection.y, _127);
            bool _144;
            if (_110 >= 0.0)
            {
                _144 = _110 <= 1.0;
            }
            else
            {
                _144 = false;
            }
            bool _148;
            if (_144)
            {
                _148 = _115 >= 0.0;
            }
            else
            {
                _148 = false;
            }
            bool _152;
            if (_148)
            {
                _152 = _115 <= 1.0;
            }
            else
            {
                _152 = false;
            }
            if (!_152)
            {
                _179 = _139;
                break;
            }
            bool _160;
            if (_128 >= 0.0)
            {
                _160 = _128 <= 1.0;
            }
            else
            {
                _160 = false;
            }
            bool _164;
            if (_160)
            {
                _164 = _133 >= 0.0;
            }
            else
            {
                _164 = false;
            }
            bool _168;
            if (_164)
            {
                _168 = _133 <= 1.0;
            }
            else
            {
                _168 = false;
            }
            if (!_168)
            {
                _179 = _121;
                break;
            }
            _179 = select(_139, _121, bool3(abs(_121.z) < abs(_139.z)));
            break;
        } while(false);
        float2 _182 = float2(0.0, OcclusionUniforms.pixel.y);
        float3 _260;
        do
        {
            float2 _185 = in.in_var_TEXCOORD0 + _182;
            float _190 = OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, _185, level(0.0)).x - OcclusionUniforms.projection.z);
            float _191 = _185.x;
            float _196 = _185.y;
            float3 _202 = float3((((2.0 * _191) - 1.0) * _190) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * _196)) * _190) / OcclusionUniforms.projection.y, _190) - _80;
            float2 _203 = in.in_var_TEXCOORD0 - _182;
            float _208 = OcclusionUniforms.projection.w / (depthTexture.sample(depthTextureSmplr, _203, level(0.0)).x - OcclusionUniforms.projection.z);
            float _209 = _203.x;
            float _214 = _203.y;
            float3 _220 = _80 - float3((((2.0 * _209) - 1.0) * _208) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * _214)) * _208) / OcclusionUniforms.projection.y, _208);
            bool _225;
            if (_191 >= 0.0)
            {
                _225 = _191 <= 1.0;
            }
            else
            {
                _225 = false;
            }
            bool _229;
            if (_225)
            {
                _229 = _196 >= 0.0;
            }
            else
            {
                _229 = false;
            }
            bool _233;
            if (_229)
            {
                _233 = _196 <= 1.0;
            }
            else
            {
                _233 = false;
            }
            if (!_233)
            {
                _260 = _220;
                break;
            }
            bool _241;
            if (_209 >= 0.0)
            {
                _241 = _209 <= 1.0;
            }
            else
            {
                _241 = false;
            }
            bool _245;
            if (_241)
            {
                _245 = _214 >= 0.0;
            }
            else
            {
                _245 = false;
            }
            bool _249;
            if (_245)
            {
                _249 = _214 <= 1.0;
            }
            else
            {
                _249 = false;
            }
            if (!_249)
            {
                _260 = _202;
                break;
            }
            _260 = select(_220, _202, bool3(abs(_202.z) < abs(_220.z)));
            break;
        } while(false);
        float3 _262 = fast::normalize(cross(_179, _260));
        float3 _268;
        if (_262.z > 0.0)
        {
            _268 = -_262;
        }
        else
        {
            _268 = _262;
        }
        float2 _273 = floor(in.in_var_TEXCOORD0 * OcclusionUniforms.pixel.zw);
        float _282 = 6.283185482025146484375 * fract(52.98291778564453125 * fract((_273.x * 0.067110560834407806396484375) + (_273.y * 0.005837149918079376220703125)));
        float _283 = OcclusionUniforms.shape.x * OcclusionUniforms.shape.x;
        float _284 = 0.00200000009499490261077880859375 * _63;
        float _286;
        float _289;
        _286 = 0.0;
        _289 = 0.0;
        float _287;
        float _290;
        for (int _291 = 0; _291 < 16; _286 = _287, _289 = _290, _291++)
        {
            float _297 = float(_291) + 0.5;
            float _300 = _282 + (_297 * 2.74889373779296875);
            float2 _306 = in.in_var_TEXCOORD0 + ((float2(cos(_300), sin(_300)) * _98) * (_297 * 0.0625));
            float _307 = _306.x;
            bool _312;
            if (_307 >= 0.0)
            {
                _312 = _307 <= 1.0;
            }
            else
            {
                _312 = false;
            }
            bool _317;
            if (_312)
            {
                _317 = _306.y >= 0.0;
            }
            else
            {
                _317 = false;
            }
            bool _322;
            if (_317)
            {
                _322 = _306.y <= 1.0;
            }
            else
            {
                _322 = false;
            }
            if (!_322)
            {
                _287 = _286;
                _290 = _289;
                continue;
            }
            float4 _328 = depthTexture.sample(depthTextureSmplr, _306, level(0.0));
            float _329 = _328.x;
            float _358;
            if (_329 < 0.999989986419677734375)
            {
                float _334 = OcclusionUniforms.projection.w / (_329 - OcclusionUniforms.projection.z);
                float3 _345 = float3((((2.0 * _307) - 1.0) * _334) / OcclusionUniforms.projection.x, ((1.0 - (2.0 * _306.y)) * _334) / OcclusionUniforms.projection.y, _334) - _80;
                float _346 = dot(_345, _345);
                float _348 = precise::max(_283 - _346, 0.0);
                _358 = _286 + (((_348 * _348) * _348) * precise::max((dot(_345, _268) - _284) / (_346 + 9.9999997473787516355514526367188e-05), 0.0));
            }
            else
            {
                _358 = _286;
            }
            _287 = _358;
            _290 = _289 + 1.0;
        }
        _378 = mix(precise::max(0.0, 1.0 - ((OcclusionUniforms.shape.y * (OcclusionUniforms.shape.x / (((_283 * _283) * _283) * precise::max(_289, 4.0)))) * _286)), 1.0, fast::clamp((_63 - OcclusionUniforms.shape.z) * OcclusionUniforms.shape.w, 0.0, 1.0));
        break;
    } while(false);
    out.out_var_SV_Target = float4(_378, _378, _378, 1.0);
    return out;
}

