#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wmissing-braces"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

template<typename T, size_t Num>
struct spvUnsafeArray
{
    T elements[Num ? Num : 1];
    
    thread T& operator [] (size_t pos) thread
    {
        return elements[pos];
    }
    constexpr const thread T& operator [] (size_t pos) const thread
    {
        return elements[pos];
    }
    
    device T& operator [] (size_t pos) device
    {
        return elements[pos];
    }
    constexpr const device T& operator [] (size_t pos) const device
    {
        return elements[pos];
    }
    
    constexpr const constant T& operator [] (size_t pos) const constant
    {
        return elements[pos];
    }
    
    threadgroup T& operator [] (size_t pos) threadgroup
    {
        return elements[pos];
    }
    constexpr const threadgroup T& operator [] (size_t pos) const threadgroup
    {
        return elements[pos];
    }
};

struct S_light
{
    float4 diffuse;
    float4 specular;
    float4 ambient;
    float4 position;
    float4 direction;
    float4 range_falloff_att0_att1;
    float4 att2_cosTheta_cosPhi_type;
};

struct S_lighting
{
    float4 globalAmbient;
    float4 materialDiffuse;
    float4 materialAmbient;
    float4 materialSpecular;
    float4 materialEmissive;
    float4 materialPower;
    int4 materialSource;
    int4 lightCount;
    S_light lights[8];
};

struct type_LightingUniforms
{
    S_lighting lighting;
};

struct type_PixelUniforms
{
    int4 colorStage[3];
    int4 alphaStage[3];
    float4 bumpMatrix[3];
    float4 textureFactor;
    float4 fogColor;
    int4 pixelFlags;
    int4 coverage;
    float4 soft;
    int4 shadow;
    float4 shadowRows[3];
    float4 water;
    float4 waterPlane;
    int4 waterFlags;
    float4 waterMotion;
    float4 waterWave;
    float4 waterSun;
    float4 waterSunColor;
    float4 waterUp;
    float4 dither;
    float4 waterFrame;
    float4 waterDrift;
};

struct type_ShadowUniforms
{
    float4 sun;
    float4 casterMap[64];
    float4 casterTile[64];
    float4 casterFade[64];
};

constant float _131 = {};
constant float _133 = {};

struct PSMain_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct PSMain_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
    float4 in_var_TEXCOORD6 [[user(locn6)]];
};

fragment PSMain_out PSMain(PSMain_in in [[stage_in]], constant type_PixelUniforms& PixelUniforms [[buffer(0)]], constant type_LightingUniforms& LightingUniforms [[buffer(1)]], constant type_ShadowUniforms& ShadowUniforms [[buffer(2)]], texture2d<float> texture0 [[texture(0)]], texture2d<float> texture1 [[texture(1)]], texture2d<float> texture2 [[texture(2)]], texture2d<float> texture3 [[texture(3)]], texture2d<float> texture4 [[texture(4)]], sampler texture0Smplr [[sampler(0)]], sampler texture1Smplr [[sampler(1)]], sampler texture2Smplr [[sampler(2)]], sampler texture3Smplr [[sampler(3)]], sampler texture4Smplr [[sampler(4)]], float4 gl_FragCoord [[position]])
{
    PSMain_out out = {};
    float3 _146 = dfdx(in.in_var_TEXCOORD5.xyz);
    float3 _147 = dfdy(in.in_var_TEXCOORD5.xyz);
    float4 _424;
    float3 _425;
    if (PixelUniforms.coverage.w != 0)
    {
        float3 _164;
        if (dot(in.in_var_TEXCOORD6.xyz, in.in_var_TEXCOORD6.xyz) > 0.0)
        {
            _164 = fast::normalize(in.in_var_TEXCOORD6.xyz) * in.in_var_TEXCOORD6.w;
        }
        else
        {
            _164 = float3(0.0);
        }
        float4 _170 = float4(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD5.w);
        float4 _195;
        do
        {
            bool _184;
            if (LightingUniforms.lighting.materialSource.x == 1)
            {
                _184 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
            }
            else
            {
                _184 = false;
            }
            if (_184)
            {
                _195 = in.in_var_TEXCOORD0;
                break;
            }
            bool _192;
            if (LightingUniforms.lighting.materialSource.x == 2)
            {
                _192 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
            }
            else
            {
                _192 = false;
            }
            if (_192)
            {
                _195 = _170;
                break;
            }
            _195 = LightingUniforms.lighting.materialDiffuse;
            break;
        } while(false);
        float4 _218;
        do
        {
            bool _207;
            if (LightingUniforms.lighting.materialSource.y == 1)
            {
                _207 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
            }
            else
            {
                _207 = false;
            }
            if (_207)
            {
                _218 = in.in_var_TEXCOORD0;
                break;
            }
            bool _215;
            if (LightingUniforms.lighting.materialSource.y == 2)
            {
                _215 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
            }
            else
            {
                _215 = false;
            }
            if (_215)
            {
                _218 = _170;
                break;
            }
            _218 = LightingUniforms.lighting.materialSpecular;
            break;
        } while(false);
        float4 _241;
        do
        {
            bool _230;
            if (LightingUniforms.lighting.materialSource.z == 1)
            {
                _230 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
            }
            else
            {
                _230 = false;
            }
            if (_230)
            {
                _241 = in.in_var_TEXCOORD0;
                break;
            }
            bool _238;
            if (LightingUniforms.lighting.materialSource.z == 2)
            {
                _238 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
            }
            else
            {
                _238 = false;
            }
            if (_238)
            {
                _241 = _170;
                break;
            }
            _241 = LightingUniforms.lighting.materialAmbient;
            break;
        } while(false);
        float4 _264;
        do
        {
            bool _253;
            if (LightingUniforms.lighting.materialSource.w == 1)
            {
                _253 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
            }
            else
            {
                _253 = false;
            }
            if (_253)
            {
                _264 = in.in_var_TEXCOORD0;
                break;
            }
            bool _261;
            if (LightingUniforms.lighting.materialSource.w == 2)
            {
                _261 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
            }
            else
            {
                _261 = false;
            }
            if (_261)
            {
                _264 = _170;
                break;
            }
            _264 = LightingUniforms.lighting.materialEmissive;
            break;
        } while(false);
        float3 _269;
        float3 _272;
        float3 _274;
        _269 = float3(0.0);
        _272 = float3(0.0);
        _274 = LightingUniforms.lighting.globalAmbient.xyz;
        float3 _275;
        float3 _270;
        float3 _273;
        for (int _276 = 0; _276 < LightingUniforms.lighting.lightCount.x; _269 = _270, _272 = _273, _274 = _275, _276++)
        {
            int _298 = int(LightingUniforms.lighting.lights[_276].att2_cosTheta_cosPhi_type.w);
            float3 _357;
            float _358;
            if (_298 == 3)
            {
                _357 = -LightingUniforms.lighting.lights[_276].direction.xyz;
                _358 = 1.0;
            }
            else
            {
                float3 _304 = LightingUniforms.lighting.lights[_276].position.xyz - in.in_var_TEXCOORD5.xyz;
                float _305 = length(_304);
                float3 _308 = _304 / float3(precise::max(_305, 9.9999996826552253889678874634872e-21));
                float _328;
                if (_305 > LightingUniforms.lighting.lights[_276].range_falloff_att0_att1.x)
                {
                    _328 = 0.0;
                }
                else
                {
                    float _321 = (LightingUniforms.lighting.lights[_276].range_falloff_att0_att1.z + (LightingUniforms.lighting.lights[_276].range_falloff_att0_att1.w * _305)) + ((LightingUniforms.lighting.lights[_276].att2_cosTheta_cosPhi_type.x * _305) * _305);
                    float _327;
                    if (_321 > 0.0)
                    {
                        _327 = 1.0 / _321;
                    }
                    else
                    {
                        _327 = 1.0;
                    }
                    _328 = _327;
                }
                float _354;
                if (_298 == 2)
                {
                    float _334 = dot(-_308, LightingUniforms.lighting.lights[_276].direction.xyz);
                    float _352;
                    if (_334 > LightingUniforms.lighting.lights[_276].att2_cosTheta_cosPhi_type.y)
                    {
                        _352 = 1.0;
                    }
                    else
                    {
                        float _351;
                        if (_334 <= LightingUniforms.lighting.lights[_276].att2_cosTheta_cosPhi_type.z)
                        {
                            _351 = 0.0;
                        }
                        else
                        {
                            _351 = powr(fast::clamp((_334 - LightingUniforms.lighting.lights[_276].att2_cosTheta_cosPhi_type.z) / (LightingUniforms.lighting.lights[_276].att2_cosTheta_cosPhi_type.y - LightingUniforms.lighting.lights[_276].att2_cosTheta_cosPhi_type.z), 0.0, 1.0), LightingUniforms.lighting.lights[_276].range_falloff_att0_att1.y);
                        }
                        _352 = _351;
                    }
                    _354 = _328 * _352;
                }
                else
                {
                    _354 = _328;
                }
                _357 = _308;
                _358 = _354;
            }
            _275 = _274 + (LightingUniforms.lighting.lights[_276].ambient.xyz * _358);
            float _361 = dot(_164, _357);
            if (_361 > 0.0)
            {
                float3 _401;
                if ((LightingUniforms.lighting.lightCount.y & 32) != 0)
                {
                    float3 _380;
                    if ((LightingUniforms.lighting.lightCount.y & 16) != 0)
                    {
                        _380 = fast::normalize(-in.in_var_TEXCOORD5.xyz);
                    }
                    else
                    {
                        _380 = float3(0.0, 0.0, -1.0);
                    }
                    float _383 = dot(_164, fast::normalize(_380 + _357));
                    bool _390;
                    if (_383 > 0.0)
                    {
                        _390 = LightingUniforms.lighting.materialPower.x > 0.0;
                    }
                    else
                    {
                        _390 = false;
                    }
                    float3 _400;
                    if (_390)
                    {
                        _400 = _269 + (LightingUniforms.lighting.lights[_276].specular.xyz * (powr(_383, LightingUniforms.lighting.materialPower.x) * _358));
                    }
                    else
                    {
                        _400 = _269;
                    }
                    _401 = _400;
                }
                else
                {
                    _401 = _269;
                }
                _270 = _401;
                _273 = _272 + (LightingUniforms.lighting.lights[_276].diffuse.xyz * (_361 * _358));
            }
            else
            {
                _270 = _269;
                _273 = _272;
            }
        }
        _424 = float4(fast::clamp(((_241.xyz * _274) + (_195.xyz * _272)) + _264.xyz, float3(0.0), float3(1.0)), fast::clamp(_195.w, 0.0, 1.0));
        _425 = float4(fast::clamp(_218.xyz * _269, float3(0.0), float3(1.0)), 0.0).xyz;
    }
    else
    {
        _424 = in.in_var_TEXCOORD0;
        _425 = in.in_var_TEXCOORD1.xyz;
    }
    float4 _429 = float4(_425, 1.0);
    spvUnsafeArray<float4, 3> _136;
    _136[0] = in.in_var_TEXCOORD2;
    _136[1] = in.in_var_TEXCOORD3;
    _136[2] = in.in_var_TEXCOORD4;
    float2 _551;
    if (PixelUniforms.waterFlags.z != 0)
    {
        bool _440 = PixelUniforms.waterFlags.x == 0;
        uint _465;
        uint _466;
        if (_440)
        {
            uint2 _462 = uint2(texture0.get_width(), texture0.get_height());
            _465 = _462.y;
            _466 = _462.x;
        }
        else
        {
            uint _458;
            uint _459;
            if (PixelUniforms.waterFlags.x == 1)
            {
                uint2 _455 = uint2(texture1.get_width(), texture1.get_height());
                _458 = _455.y;
                _459 = _455.x;
            }
            else
            {
                uint2 _450 = uint2(texture2.get_width(), texture2.get_height());
                _458 = _450.y;
                _459 = _450.x;
            }
            _465 = _458;
            _466 = _459;
        }
        float2 _471 = float2(1.0) / precise::max(float2(float(_466), float(_465)), float2(1.0));
        float2 _486 = ((_136[PixelUniforms.waterFlags.x].xy / float2((_136[PixelUniforms.waterFlags.x].w != 0.0) ? _136[PixelUniforms.waterFlags.x].w : 1.0)) * PixelUniforms.waterWave.x) + PixelUniforms.waterMotion.zw;
        float4 _500;
        do
        {
            if (_440)
            {
                _500 = texture0.sample(texture0Smplr, _486);
                break;
            }
            if (PixelUniforms.waterFlags.x == 1)
            {
                _500 = texture1.sample(texture1Smplr, _486);
                break;
            }
            _500 = texture2.sample(texture2Smplr, _486);
            break;
        } while(false);
        float _502 = dot(_500.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625));
        float2 _506 = _486 + float2(2.0 * _471.x, 0.0);
        float4 _520;
        do
        {
            if (_440)
            {
                _520 = texture0.sample(texture0Smplr, _506);
                break;
            }
            if (PixelUniforms.waterFlags.x == 1)
            {
                _520 = texture1.sample(texture1Smplr, _506);
                break;
            }
            _520 = texture2.sample(texture2Smplr, _506);
            break;
        } while(false);
        float2 _526 = _486 + float2(0.0, 2.0 * _471.y);
        float4 _540;
        do
        {
            if (_440)
            {
                _540 = texture0.sample(texture0Smplr, _526);
                break;
            }
            if (PixelUniforms.waterFlags.x == 1)
            {
                _540 = texture1.sample(texture1Smplr, _526);
                break;
            }
            _540 = texture2.sample(texture2Smplr, _526);
            break;
        } while(false);
        _551 = PixelUniforms.waterMotion.xy + (float2(dot(_520.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)) - _502, dot(_540.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)) - _502) * PixelUniforms.waterWave.y);
    }
    else
    {
        _551 = float2(0.0);
    }
    int _554 = int(PixelUniforms.waterFrame.y);
    bool _557 = PixelUniforms.waterFrame.z != 0.0;
    float4 _582;
    if (_557)
    {
        _582 = texture4.sample(texture4Smplr, (((_136[_554].xy / float2((_136[_554].w != 0.0) ? _136[_554].w : 1.0)) + select(float2(0.0), _551, bool2(_554 == PixelUniforms.waterFlags.x))) + (PixelUniforms.waterDrift.xy * (1.0 - PixelUniforms.waterFrame.x))));
    }
    else
    {
        _582 = float4(0.0);
    }
    bool _588 = 0 == PixelUniforms.waterFlags.x;
    bool _594;
    if (_557)
    {
        _594 = _554 == 0;
    }
    else
    {
        _594 = false;
    }
    float2 _605;
    if (_594)
    {
        _605 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
    }
    else
    {
        _605 = float2(0.0);
    }
    int _617;
    float4 _691;
    do
    {
        float2 _615 = (_136[0].xy / float2((_136[0].w != 0.0) ? _136[0].w : 1.0)) + (select(float2(0.0), _551, bool2(_588)) + _605);
        _617 = PixelUniforms.coverage.y;
        if ((_617 & 1) != 0)
        {
            uint2 _624 = uint2(texture0.get_width(), texture0.get_height());
            float2 _629 = float2(float(_624.x), float(_624.y));
            float2 _631 = (_615 * _629) - float2(0.5);
            float2 _632 = fract(_631);
            float2 _633 = _631 - _632;
            float2 _634 = _632 * _632;
            float2 _635 = _634 * _632;
            float2 _636 = _632 * 3.0;
            float2 _638 = _634 * 3.0;
            float2 _644 = _635 * 3.0;
            float2 _646 = ((float2(4.0) - (_634 * 6.0)) + _644) * float2(0.16666667163372039794921875);
            float2 _651 = _635 * float2(0.16666667163372039794921875);
            float2 _652 = ((((float2(1.0) - _636) + _638) - _635) * float2(0.16666667163372039794921875)) + _646;
            float2 _653 = ((((float2(1.0) + _636) + _638) - _644) * float2(0.16666667163372039794921875)) + _651;
            float2 _657 = ((_633 - float2(0.5)) + (_646 / _652)) / _629;
            float2 _661 = ((_633 + float2(1.5)) + (_651 / _653)) / _629;
            float _666 = _652.x;
            float _672 = _653.x;
            _691 = (((texture0.sample(texture0Smplr, _657) * _666) + (texture0.sample(texture0Smplr, float2(_661.x, _657.y)) * _672)) * _652.y) + (((texture0.sample(texture0Smplr, float2(_657.x, _661.y)) * _666) + (texture0.sample(texture0Smplr, _661) * _672)) * _653.y);
            break;
        }
        _691 = texture0.sample(texture0Smplr, _615);
        break;
    } while(false);
    bool _695;
    if (_557)
    {
        _695 = 0 == _554;
    }
    else
    {
        _695 = false;
    }
    float4 _702;
    if (_695)
    {
        _702 = mix(_691, _582, float4(PixelUniforms.waterFrame.x));
    }
    else
    {
        _702 = _691;
    }
    int _704 = PixelUniforms.colorStage[0].y & 15;
    bool _711;
    if (_704 != 2)
    {
        _711 = (PixelUniforms.colorStage[0].z & 15) == 2;
    }
    else
    {
        _711 = true;
    }
    bool _729;
    if (!_711)
    {
        bool _728;
        if (PixelUniforms.alphaStage[0].x != 1)
        {
            bool _727;
            if ((PixelUniforms.alphaStage[0].y & 15) != 2)
            {
                _727 = (PixelUniforms.alphaStage[0].z & 15) == 2;
            }
            else
            {
                _727 = true;
            }
            _728 = _727;
        }
        else
        {
            _728 = false;
        }
        _729 = _728;
    }
    else
    {
        _729 = true;
    }
    bool _738;
    if (PixelUniforms.colorStage[0].x != 1)
    {
        _738 = !((PixelUniforms.colorStage[0].w == 0) ? _729 : false);
    }
    else
    {
        _738 = false;
    }
    bool _746;
    if (_738)
    {
        bool _745;
        if (PixelUniforms.colorStage[0].x != 22)
        {
            _745 = PixelUniforms.colorStage[0].x == 23;
        }
        else
        {
            _745 = true;
        }
        _746 = _745;
    }
    else
    {
        _746 = false;
    }
    bool _750;
    if (_738)
    {
        _750 = !_746;
    }
    else
    {
        _750 = false;
    }
    float4 _1031;
    if (_750)
    {
        float4 _762;
        switch (_704)
        {
            case 0:
            {
                _762 = _424;
                break;
            }
            case 1:
            {
                _762 = _424;
                break;
            }
            case 2:
            {
                _762 = _702;
                break;
            }
            case 3:
            {
                _762 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _762 = _429;
                break;
            }
            default:
            {
                _762 = float4(0.0);
                break;
            }
        }
        float4 _768;
        if ((PixelUniforms.colorStage[0].y & 32) != 0)
        {
            _768 = _762.wwww;
        }
        else
        {
            _768 = _762;
        }
        float4 _774;
        if ((PixelUniforms.colorStage[0].y & 16) != 0)
        {
            _774 = float4(1.0) - _768;
        }
        else
        {
            _774 = _768;
        }
        float4 _786;
        switch (PixelUniforms.colorStage[0].z & 15)
        {
            case 0:
            {
                _786 = _424;
                break;
            }
            case 1:
            {
                _786 = _424;
                break;
            }
            case 2:
            {
                _786 = _702;
                break;
            }
            case 3:
            {
                _786 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _786 = _429;
                break;
            }
            default:
            {
                _786 = float4(0.0);
                break;
            }
        }
        float4 _792;
        if ((PixelUniforms.colorStage[0].z & 32) != 0)
        {
            _792 = _786.wwww;
        }
        else
        {
            _792 = _786;
        }
        float4 _798;
        if ((PixelUniforms.colorStage[0].z & 16) != 0)
        {
            _798 = float4(1.0) - _792;
        }
        else
        {
            _798 = _792;
        }
        float4 _901;
        switch (PixelUniforms.colorStage[0].x)
        {
            case 2:
            {
                _901 = _774;
                break;
            }
            case 3:
            {
                _901 = _798;
                break;
            }
            case 4:
            {
                _901 = _774 * _798;
                break;
            }
            case 5:
            {
                _901 = (_774 * _798) * 2.0;
                break;
            }
            case 6:
            {
                _901 = (_774 * _798) * 4.0;
                break;
            }
            case 7:
            {
                _901 = _774 + _798;
                break;
            }
            case 8:
            {
                _901 = (_774 + _798) - float4(0.5);
                break;
            }
            case 9:
            {
                _901 = ((_774 + _798) - float4(0.5)) * 2.0;
                break;
            }
            case 10:
            {
                _901 = _774 - _798;
                break;
            }
            case 11:
            {
                _901 = (_774 + _798) - (_774 * _798);
                break;
            }
            case 12:
            {
                _901 = mix(_798, _774, float4(_424.w));
                break;
            }
            case 13:
            {
                _901 = mix(_798, _774, float4(_702.w));
                break;
            }
            case 14:
            {
                _901 = mix(_798, _774, float4(PixelUniforms.textureFactor.w));
                break;
            }
            case 15:
            {
                _901 = _774 + (_798 * (1.0 - _702.w));
                break;
            }
            case 16:
            {
                _901 = mix(_798, _774, float4(_424.w));
                break;
            }
            case 18:
            {
                _901 = float4(_774.xyz + (_798.xyz * _774.w), _131);
                break;
            }
            case 19:
            {
                _901 = float4((_774.xyz * _798.xyz) + float3(_774.w), _131);
                break;
            }
            case 20:
            {
                _901 = float4((_798.xyz * (1.0 - _774.w)) + _774.xyz, _131);
                break;
            }
            case 21:
            {
                _901 = float4(((float3(1.0) - _774.xyz) * _798.xyz) + float3(_774.w), _131);
                break;
            }
            case 24:
            {
                _901 = float4(fast::clamp(dot(_774.xyz - float3(0.5), _798.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                break;
            }
            default:
            {
                _901 = _424;
                break;
            }
        }
        float _1025;
        if (PixelUniforms.alphaStage[0].x != 1)
        {
            float4 _918;
            switch (PixelUniforms.alphaStage[0].y & 15)
            {
                case 0:
                {
                    _918 = _424;
                    break;
                }
                case 1:
                {
                    _918 = _424;
                    break;
                }
                case 2:
                {
                    _918 = _702;
                    break;
                }
                case 3:
                {
                    _918 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _918 = _429;
                    break;
                }
                default:
                {
                    _918 = float4(0.0);
                    break;
                }
            }
            float4 _924;
            if ((PixelUniforms.alphaStage[0].y & 32) != 0)
            {
                _924 = _918.wwww;
            }
            else
            {
                _924 = _918;
            }
            float4 _930;
            if ((PixelUniforms.alphaStage[0].y & 16) != 0)
            {
                _930 = float4(1.0) - _924;
            }
            else
            {
                _930 = _924;
            }
            float4 _942;
            switch (PixelUniforms.alphaStage[0].z & 15)
            {
                case 0:
                {
                    _942 = _424;
                    break;
                }
                case 1:
                {
                    _942 = _424;
                    break;
                }
                case 2:
                {
                    _942 = _702;
                    break;
                }
                case 3:
                {
                    _942 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _942 = _429;
                    break;
                }
                default:
                {
                    _942 = float4(0.0);
                    break;
                }
            }
            float4 _948;
            if ((PixelUniforms.alphaStage[0].z & 32) != 0)
            {
                _948 = _942.wwww;
            }
            else
            {
                _948 = _942;
            }
            float4 _954;
            if ((PixelUniforms.alphaStage[0].z & 16) != 0)
            {
                _954 = float4(1.0) - _948;
            }
            else
            {
                _954 = _948;
            }
            float4 _1023;
            switch (PixelUniforms.alphaStage[0].x)
            {
                case 2:
                {
                    _1023 = _930;
                    break;
                }
                case 3:
                {
                    _1023 = _954;
                    break;
                }
                case 4:
                {
                    _1023 = _930 * _954;
                    break;
                }
                case 5:
                {
                    _1023 = (_930 * _954) * 2.0;
                    break;
                }
                case 6:
                {
                    _1023 = (_930 * _954) * 4.0;
                    break;
                }
                case 7:
                {
                    _1023 = _930 + _954;
                    break;
                }
                case 8:
                {
                    _1023 = (_930 + _954) - float4(0.5);
                    break;
                }
                case 9:
                {
                    _1023 = ((_930 + _954) - float4(0.5)) * 2.0;
                    break;
                }
                case 10:
                {
                    _1023 = _930 - _954;
                    break;
                }
                case 11:
                {
                    _1023 = (_930 + _954) - (_930 * _954);
                    break;
                }
                case 12:
                {
                    _1023 = mix(_954, _930, float4(_424.w));
                    break;
                }
                case 13:
                {
                    _1023 = mix(_954, _930, float4(_702.w));
                    break;
                }
                case 14:
                {
                    _1023 = mix(_954, _930, float4(PixelUniforms.textureFactor.w));
                    break;
                }
                case 15:
                {
                    _1023 = _930 + (_954 * (1.0 - _702.w));
                    break;
                }
                case 16:
                {
                    _1023 = mix(_954, _930, float4(_424.w));
                    break;
                }
                case 18:
                {
                    _1023 = float4(_133, _133, _133, _930.w);
                    break;
                }
                case 19:
                {
                    _1023 = float4(_133, _133, _133, _930.w);
                    break;
                }
                case 20:
                {
                    _1023 = float4(_133, _133, _133, _930.w);
                    break;
                }
                case 21:
                {
                    _1023 = float4(_133, _133, _133, _930.w);
                    break;
                }
                case 24:
                {
                    _1023 = float4(fast::clamp(dot(_930.xyz - float3(0.5), _954.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                    break;
                }
                default:
                {
                    _1023 = _424;
                    break;
                }
            }
            _1025 = _1023.w;
        }
        else
        {
            _1025 = _424.w;
        }
        _1031 = fast::clamp(float4(_901.xyz, _1025), float4(0.0), float4(1.0));
    }
    else
    {
        _1031 = _424;
    }
    float2 _1050;
    if (_746)
    {
        _1050 = float2((PixelUniforms.bumpMatrix[0].x * _702.x) + (PixelUniforms.bumpMatrix[0].z * _702.y), (PixelUniforms.bumpMatrix[0].y * _702.x) + (PixelUniforms.bumpMatrix[0].w * _702.y));
    }
    else
    {
        _1050 = float2(0.0);
    }
    bool _1056 = 1 == PixelUniforms.waterFlags.x;
    bool _1063;
    if (_557)
    {
        _1063 = _554 == 1;
    }
    else
    {
        _1063 = false;
    }
    float2 _1074;
    if (_1063)
    {
        _1074 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
    }
    else
    {
        _1074 = float2(0.0);
    }
    float4 _1158;
    do
    {
        float2 _1084 = (_136[1].xy / float2((_136[1].w != 0.0) ? _136[1].w : 1.0)) + ((_1050 + select(float2(0.0), _551, bool2(_1056))) + _1074);
        if ((_617 & 2) != 0)
        {
            uint2 _1091 = uint2(texture1.get_width(), texture1.get_height());
            float2 _1096 = float2(float(_1091.x), float(_1091.y));
            float2 _1098 = (_1084 * _1096) - float2(0.5);
            float2 _1099 = fract(_1098);
            float2 _1100 = _1098 - _1099;
            float2 _1101 = _1099 * _1099;
            float2 _1102 = _1101 * _1099;
            float2 _1103 = _1099 * 3.0;
            float2 _1105 = _1101 * 3.0;
            float2 _1111 = _1102 * 3.0;
            float2 _1113 = ((float2(4.0) - (_1101 * 6.0)) + _1111) * float2(0.16666667163372039794921875);
            float2 _1118 = _1102 * float2(0.16666667163372039794921875);
            float2 _1119 = ((((float2(1.0) - _1103) + _1105) - _1102) * float2(0.16666667163372039794921875)) + _1113;
            float2 _1120 = ((((float2(1.0) + _1103) + _1105) - _1111) * float2(0.16666667163372039794921875)) + _1118;
            float2 _1124 = ((_1100 - float2(0.5)) + (_1113 / _1119)) / _1096;
            float2 _1128 = ((_1100 + float2(1.5)) + (_1118 / _1120)) / _1096;
            float _1133 = _1119.x;
            float _1139 = _1120.x;
            _1158 = (((texture1.sample(texture1Smplr, _1124) * _1133) + (texture1.sample(texture1Smplr, float2(_1128.x, _1124.y)) * _1139)) * _1119.y) + (((texture1.sample(texture1Smplr, float2(_1124.x, _1128.y)) * _1133) + (texture1.sample(texture1Smplr, _1128) * _1139)) * _1120.y);
            break;
        }
        _1158 = texture1.sample(texture1Smplr, _1084);
        break;
    } while(false);
    bool _1162;
    if (_557)
    {
        _1162 = 1 == _554;
    }
    else
    {
        _1162 = false;
    }
    float4 _1169;
    if (_1162)
    {
        _1169 = mix(_1158, _582, float4(PixelUniforms.waterFrame.x));
    }
    else
    {
        _1169 = _1158;
    }
    int _1171 = PixelUniforms.colorStage[1].y & 15;
    bool _1178;
    if (_1171 != 2)
    {
        _1178 = (PixelUniforms.colorStage[1].z & 15) == 2;
    }
    else
    {
        _1178 = true;
    }
    bool _1196;
    if (!_1178)
    {
        bool _1195;
        if (PixelUniforms.alphaStage[1].x != 1)
        {
            bool _1194;
            if ((PixelUniforms.alphaStage[1].y & 15) != 2)
            {
                _1194 = (PixelUniforms.alphaStage[1].z & 15) == 2;
            }
            else
            {
                _1194 = true;
            }
            _1195 = _1194;
        }
        else
        {
            _1195 = false;
        }
        _1196 = _1195;
    }
    else
    {
        _1196 = true;
    }
    bool _1201;
    if (_738)
    {
        _1201 = PixelUniforms.colorStage[1].x != 1;
    }
    else
    {
        _1201 = false;
    }
    bool _1208;
    if (_1201)
    {
        _1208 = !((PixelUniforms.colorStage[1].w == 0) ? _1196 : false);
    }
    else
    {
        _1208 = false;
    }
    bool _1217;
    if (_1208)
    {
        bool _1216;
        if (PixelUniforms.colorStage[1].x != 22)
        {
            _1216 = PixelUniforms.colorStage[1].x == 23;
        }
        else
        {
            _1216 = true;
        }
        _1217 = _1216;
    }
    else
    {
        _1217 = false;
    }
    bool _1221;
    if (_1208)
    {
        _1221 = !_1217;
    }
    else
    {
        _1221 = false;
    }
    float4 _1504;
    if (_1221)
    {
        float4 _1234;
        switch (_1171)
        {
            case 0:
            {
                _1234 = _424;
                break;
            }
            case 1:
            {
                _1234 = _1031;
                break;
            }
            case 2:
            {
                _1234 = _1169;
                break;
            }
            case 3:
            {
                _1234 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1234 = _429;
                break;
            }
            default:
            {
                _1234 = float4(0.0);
                break;
            }
        }
        float4 _1240;
        if ((PixelUniforms.colorStage[1].y & 32) != 0)
        {
            _1240 = _1234.wwww;
        }
        else
        {
            _1240 = _1234;
        }
        float4 _1246;
        if ((PixelUniforms.colorStage[1].y & 16) != 0)
        {
            _1246 = float4(1.0) - _1240;
        }
        else
        {
            _1246 = _1240;
        }
        float4 _1258;
        switch (PixelUniforms.colorStage[1].z & 15)
        {
            case 0:
            {
                _1258 = _424;
                break;
            }
            case 1:
            {
                _1258 = _1031;
                break;
            }
            case 2:
            {
                _1258 = _1169;
                break;
            }
            case 3:
            {
                _1258 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1258 = _429;
                break;
            }
            default:
            {
                _1258 = float4(0.0);
                break;
            }
        }
        float4 _1264;
        if ((PixelUniforms.colorStage[1].z & 32) != 0)
        {
            _1264 = _1258.wwww;
        }
        else
        {
            _1264 = _1258;
        }
        float4 _1270;
        if ((PixelUniforms.colorStage[1].z & 16) != 0)
        {
            _1270 = float4(1.0) - _1264;
        }
        else
        {
            _1270 = _1264;
        }
        float4 _1373;
        switch (PixelUniforms.colorStage[1].x)
        {
            case 2:
            {
                _1373 = _1246;
                break;
            }
            case 3:
            {
                _1373 = _1270;
                break;
            }
            case 4:
            {
                _1373 = _1246 * _1270;
                break;
            }
            case 5:
            {
                _1373 = (_1246 * _1270) * 2.0;
                break;
            }
            case 6:
            {
                _1373 = (_1246 * _1270) * 4.0;
                break;
            }
            case 7:
            {
                _1373 = _1246 + _1270;
                break;
            }
            case 8:
            {
                _1373 = (_1246 + _1270) - float4(0.5);
                break;
            }
            case 9:
            {
                _1373 = ((_1246 + _1270) - float4(0.5)) * 2.0;
                break;
            }
            case 10:
            {
                _1373 = _1246 - _1270;
                break;
            }
            case 11:
            {
                _1373 = (_1246 + _1270) - (_1246 * _1270);
                break;
            }
            case 12:
            {
                _1373 = mix(_1270, _1246, float4(_424.w));
                break;
            }
            case 13:
            {
                _1373 = mix(_1270, _1246, float4(_1169.w));
                break;
            }
            case 14:
            {
                _1373 = mix(_1270, _1246, float4(PixelUniforms.textureFactor.w));
                break;
            }
            case 15:
            {
                _1373 = _1246 + (_1270 * (1.0 - _1169.w));
                break;
            }
            case 16:
            {
                _1373 = mix(_1270, _1246, float4(_1031.w));
                break;
            }
            case 18:
            {
                _1373 = float4(_1246.xyz + (_1270.xyz * _1246.w), _131);
                break;
            }
            case 19:
            {
                _1373 = float4((_1246.xyz * _1270.xyz) + float3(_1246.w), _131);
                break;
            }
            case 20:
            {
                _1373 = float4((_1270.xyz * (1.0 - _1246.w)) + _1246.xyz, _131);
                break;
            }
            case 21:
            {
                _1373 = float4(((float3(1.0) - _1246.xyz) * _1270.xyz) + float3(_1246.w), _131);
                break;
            }
            case 24:
            {
                _1373 = float4(fast::clamp(dot(_1246.xyz - float3(0.5), _1270.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                break;
            }
            default:
            {
                _1373 = _1031;
                break;
            }
        }
        float _1498;
        if (PixelUniforms.alphaStage[1].x != 1)
        {
            float4 _1390;
            switch (PixelUniforms.alphaStage[1].y & 15)
            {
                case 0:
                {
                    _1390 = _424;
                    break;
                }
                case 1:
                {
                    _1390 = _1031;
                    break;
                }
                case 2:
                {
                    _1390 = _1169;
                    break;
                }
                case 3:
                {
                    _1390 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1390 = _429;
                    break;
                }
                default:
                {
                    _1390 = float4(0.0);
                    break;
                }
            }
            float4 _1396;
            if ((PixelUniforms.alphaStage[1].y & 32) != 0)
            {
                _1396 = _1390.wwww;
            }
            else
            {
                _1396 = _1390;
            }
            float4 _1402;
            if ((PixelUniforms.alphaStage[1].y & 16) != 0)
            {
                _1402 = float4(1.0) - _1396;
            }
            else
            {
                _1402 = _1396;
            }
            float4 _1414;
            switch (PixelUniforms.alphaStage[1].z & 15)
            {
                case 0:
                {
                    _1414 = _424;
                    break;
                }
                case 1:
                {
                    _1414 = _1031;
                    break;
                }
                case 2:
                {
                    _1414 = _1169;
                    break;
                }
                case 3:
                {
                    _1414 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1414 = _429;
                    break;
                }
                default:
                {
                    _1414 = float4(0.0);
                    break;
                }
            }
            float4 _1420;
            if ((PixelUniforms.alphaStage[1].z & 32) != 0)
            {
                _1420 = _1414.wwww;
            }
            else
            {
                _1420 = _1414;
            }
            float4 _1426;
            if ((PixelUniforms.alphaStage[1].z & 16) != 0)
            {
                _1426 = float4(1.0) - _1420;
            }
            else
            {
                _1426 = _1420;
            }
            float4 _1496;
            switch (PixelUniforms.alphaStage[1].x)
            {
                case 2:
                {
                    _1496 = _1402;
                    break;
                }
                case 3:
                {
                    _1496 = _1426;
                    break;
                }
                case 4:
                {
                    _1496 = _1402 * _1426;
                    break;
                }
                case 5:
                {
                    _1496 = (_1402 * _1426) * 2.0;
                    break;
                }
                case 6:
                {
                    _1496 = (_1402 * _1426) * 4.0;
                    break;
                }
                case 7:
                {
                    _1496 = _1402 + _1426;
                    break;
                }
                case 8:
                {
                    _1496 = (_1402 + _1426) - float4(0.5);
                    break;
                }
                case 9:
                {
                    _1496 = ((_1402 + _1426) - float4(0.5)) * 2.0;
                    break;
                }
                case 10:
                {
                    _1496 = _1402 - _1426;
                    break;
                }
                case 11:
                {
                    _1496 = (_1402 + _1426) - (_1402 * _1426);
                    break;
                }
                case 12:
                {
                    _1496 = mix(_1426, _1402, float4(_424.w));
                    break;
                }
                case 13:
                {
                    _1496 = mix(_1426, _1402, float4(_1169.w));
                    break;
                }
                case 14:
                {
                    _1496 = mix(_1426, _1402, float4(PixelUniforms.textureFactor.w));
                    break;
                }
                case 15:
                {
                    _1496 = _1402 + (_1426 * (1.0 - _1169.w));
                    break;
                }
                case 16:
                {
                    _1496 = mix(_1426, _1402, float4(_1031.w));
                    break;
                }
                case 18:
                {
                    _1496 = float4(_133, _133, _133, _1402.w);
                    break;
                }
                case 19:
                {
                    _1496 = float4(_133, _133, _133, _1402.w);
                    break;
                }
                case 20:
                {
                    _1496 = float4(_133, _133, _133, _1402.w);
                    break;
                }
                case 21:
                {
                    _1496 = float4(_133, _133, _133, _1402.w);
                    break;
                }
                case 24:
                {
                    _1496 = float4(fast::clamp(dot(_1402.xyz - float3(0.5), _1426.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                    break;
                }
                default:
                {
                    _1496 = _1031;
                    break;
                }
            }
            _1498 = _1496.w;
        }
        else
        {
            _1498 = _1031.w;
        }
        _1504 = fast::clamp(float4(_1373.xyz, _1498), float4(0.0), float4(1.0));
    }
    else
    {
        _1504 = _1031;
    }
    float2 _1523;
    if (_1217)
    {
        _1523 = float2((PixelUniforms.bumpMatrix[1].x * _1169.x) + (PixelUniforms.bumpMatrix[1].z * _1169.y), (PixelUniforms.bumpMatrix[1].y * _1169.x) + (PixelUniforms.bumpMatrix[1].w * _1169.y));
    }
    else
    {
        _1523 = float2(0.0);
    }
    bool _1536;
    if (_557)
    {
        _1536 = _554 == 2;
    }
    else
    {
        _1536 = false;
    }
    float2 _1547;
    if (_1536)
    {
        _1547 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
    }
    else
    {
        _1547 = float2(0.0);
    }
    float4 _1631;
    do
    {
        float2 _1557 = (_136[2].xy / float2((_136[2].w != 0.0) ? _136[2].w : 1.0)) + ((_1523 + select(float2(0.0), _551, bool2(2 == PixelUniforms.waterFlags.x))) + _1547);
        if ((_617 & 4) != 0)
        {
            uint2 _1564 = uint2(texture2.get_width(), texture2.get_height());
            float2 _1569 = float2(float(_1564.x), float(_1564.y));
            float2 _1571 = (_1557 * _1569) - float2(0.5);
            float2 _1572 = fract(_1571);
            float2 _1573 = _1571 - _1572;
            float2 _1574 = _1572 * _1572;
            float2 _1575 = _1574 * _1572;
            float2 _1576 = _1572 * 3.0;
            float2 _1578 = _1574 * 3.0;
            float2 _1584 = _1575 * 3.0;
            float2 _1586 = ((float2(4.0) - (_1574 * 6.0)) + _1584) * float2(0.16666667163372039794921875);
            float2 _1591 = _1575 * float2(0.16666667163372039794921875);
            float2 _1592 = ((((float2(1.0) - _1576) + _1578) - _1575) * float2(0.16666667163372039794921875)) + _1586;
            float2 _1593 = ((((float2(1.0) + _1576) + _1578) - _1584) * float2(0.16666667163372039794921875)) + _1591;
            float2 _1597 = ((_1573 - float2(0.5)) + (_1586 / _1592)) / _1569;
            float2 _1601 = ((_1573 + float2(1.5)) + (_1591 / _1593)) / _1569;
            float _1606 = _1592.x;
            float _1612 = _1593.x;
            _1631 = (((texture2.sample(texture2Smplr, _1597) * _1606) + (texture2.sample(texture2Smplr, float2(_1601.x, _1597.y)) * _1612)) * _1592.y) + (((texture2.sample(texture2Smplr, float2(_1597.x, _1601.y)) * _1606) + (texture2.sample(texture2Smplr, _1601) * _1612)) * _1593.y);
            break;
        }
        _1631 = texture2.sample(texture2Smplr, _1557);
        break;
    } while(false);
    bool _1635;
    if (_557)
    {
        _1635 = 2 == _554;
    }
    else
    {
        _1635 = false;
    }
    float4 _1642;
    if (_1635)
    {
        _1642 = mix(_1631, _582, float4(PixelUniforms.waterFrame.x));
    }
    else
    {
        _1642 = _1631;
    }
    int _1644 = PixelUniforms.colorStage[2].y & 15;
    bool _1651;
    if (_1644 != 2)
    {
        _1651 = (PixelUniforms.colorStage[2].z & 15) == 2;
    }
    else
    {
        _1651 = true;
    }
    bool _1669;
    if (!_1651)
    {
        bool _1668;
        if (PixelUniforms.alphaStage[2].x != 1)
        {
            bool _1667;
            if ((PixelUniforms.alphaStage[2].y & 15) != 2)
            {
                _1667 = (PixelUniforms.alphaStage[2].z & 15) == 2;
            }
            else
            {
                _1667 = true;
            }
            _1668 = _1667;
        }
        else
        {
            _1668 = false;
        }
        _1669 = _1668;
    }
    else
    {
        _1669 = true;
    }
    bool _1674;
    if (_1208)
    {
        _1674 = PixelUniforms.colorStage[2].x != 1;
    }
    else
    {
        _1674 = false;
    }
    bool _1681;
    if (_1674)
    {
        _1681 = !((PixelUniforms.colorStage[2].w == 0) ? _1669 : false);
    }
    else
    {
        _1681 = false;
    }
    bool _1690;
    if (_1681)
    {
        bool _1689;
        if (PixelUniforms.colorStage[2].x != 22)
        {
            _1689 = PixelUniforms.colorStage[2].x == 23;
        }
        else
        {
            _1689 = true;
        }
        _1690 = _1689;
    }
    else
    {
        _1690 = false;
    }
    bool _1694;
    if (_1681)
    {
        _1694 = !_1690;
    }
    else
    {
        _1694 = false;
    }
    float4 _1977;
    if (_1694)
    {
        float4 _1707;
        switch (_1644)
        {
            case 0:
            {
                _1707 = _424;
                break;
            }
            case 1:
            {
                _1707 = _1504;
                break;
            }
            case 2:
            {
                _1707 = _1642;
                break;
            }
            case 3:
            {
                _1707 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1707 = _429;
                break;
            }
            default:
            {
                _1707 = float4(0.0);
                break;
            }
        }
        float4 _1713;
        if ((PixelUniforms.colorStage[2].y & 32) != 0)
        {
            _1713 = _1707.wwww;
        }
        else
        {
            _1713 = _1707;
        }
        float4 _1719;
        if ((PixelUniforms.colorStage[2].y & 16) != 0)
        {
            _1719 = float4(1.0) - _1713;
        }
        else
        {
            _1719 = _1713;
        }
        float4 _1731;
        switch (PixelUniforms.colorStage[2].z & 15)
        {
            case 0:
            {
                _1731 = _424;
                break;
            }
            case 1:
            {
                _1731 = _1504;
                break;
            }
            case 2:
            {
                _1731 = _1642;
                break;
            }
            case 3:
            {
                _1731 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1731 = _429;
                break;
            }
            default:
            {
                _1731 = float4(0.0);
                break;
            }
        }
        float4 _1737;
        if ((PixelUniforms.colorStage[2].z & 32) != 0)
        {
            _1737 = _1731.wwww;
        }
        else
        {
            _1737 = _1731;
        }
        float4 _1743;
        if ((PixelUniforms.colorStage[2].z & 16) != 0)
        {
            _1743 = float4(1.0) - _1737;
        }
        else
        {
            _1743 = _1737;
        }
        float4 _1846;
        switch (PixelUniforms.colorStage[2].x)
        {
            case 2:
            {
                _1846 = _1719;
                break;
            }
            case 3:
            {
                _1846 = _1743;
                break;
            }
            case 4:
            {
                _1846 = _1719 * _1743;
                break;
            }
            case 5:
            {
                _1846 = (_1719 * _1743) * 2.0;
                break;
            }
            case 6:
            {
                _1846 = (_1719 * _1743) * 4.0;
                break;
            }
            case 7:
            {
                _1846 = _1719 + _1743;
                break;
            }
            case 8:
            {
                _1846 = (_1719 + _1743) - float4(0.5);
                break;
            }
            case 9:
            {
                _1846 = ((_1719 + _1743) - float4(0.5)) * 2.0;
                break;
            }
            case 10:
            {
                _1846 = _1719 - _1743;
                break;
            }
            case 11:
            {
                _1846 = (_1719 + _1743) - (_1719 * _1743);
                break;
            }
            case 12:
            {
                _1846 = mix(_1743, _1719, float4(_424.w));
                break;
            }
            case 13:
            {
                _1846 = mix(_1743, _1719, float4(_1642.w));
                break;
            }
            case 14:
            {
                _1846 = mix(_1743, _1719, float4(PixelUniforms.textureFactor.w));
                break;
            }
            case 15:
            {
                _1846 = _1719 + (_1743 * (1.0 - _1642.w));
                break;
            }
            case 16:
            {
                _1846 = mix(_1743, _1719, float4(_1504.w));
                break;
            }
            case 18:
            {
                _1846 = float4(_1719.xyz + (_1743.xyz * _1719.w), _131);
                break;
            }
            case 19:
            {
                _1846 = float4((_1719.xyz * _1743.xyz) + float3(_1719.w), _131);
                break;
            }
            case 20:
            {
                _1846 = float4((_1743.xyz * (1.0 - _1719.w)) + _1719.xyz, _131);
                break;
            }
            case 21:
            {
                _1846 = float4(((float3(1.0) - _1719.xyz) * _1743.xyz) + float3(_1719.w), _131);
                break;
            }
            case 24:
            {
                _1846 = float4(fast::clamp(dot(_1719.xyz - float3(0.5), _1743.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                break;
            }
            default:
            {
                _1846 = _1504;
                break;
            }
        }
        float _1971;
        if (PixelUniforms.alphaStage[2].x != 1)
        {
            float4 _1863;
            switch (PixelUniforms.alphaStage[2].y & 15)
            {
                case 0:
                {
                    _1863 = _424;
                    break;
                }
                case 1:
                {
                    _1863 = _1504;
                    break;
                }
                case 2:
                {
                    _1863 = _1642;
                    break;
                }
                case 3:
                {
                    _1863 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1863 = _429;
                    break;
                }
                default:
                {
                    _1863 = float4(0.0);
                    break;
                }
            }
            float4 _1869;
            if ((PixelUniforms.alphaStage[2].y & 32) != 0)
            {
                _1869 = _1863.wwww;
            }
            else
            {
                _1869 = _1863;
            }
            float4 _1875;
            if ((PixelUniforms.alphaStage[2].y & 16) != 0)
            {
                _1875 = float4(1.0) - _1869;
            }
            else
            {
                _1875 = _1869;
            }
            float4 _1887;
            switch (PixelUniforms.alphaStage[2].z & 15)
            {
                case 0:
                {
                    _1887 = _424;
                    break;
                }
                case 1:
                {
                    _1887 = _1504;
                    break;
                }
                case 2:
                {
                    _1887 = _1642;
                    break;
                }
                case 3:
                {
                    _1887 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1887 = _429;
                    break;
                }
                default:
                {
                    _1887 = float4(0.0);
                    break;
                }
            }
            float4 _1893;
            if ((PixelUniforms.alphaStage[2].z & 32) != 0)
            {
                _1893 = _1887.wwww;
            }
            else
            {
                _1893 = _1887;
            }
            float4 _1899;
            if ((PixelUniforms.alphaStage[2].z & 16) != 0)
            {
                _1899 = float4(1.0) - _1893;
            }
            else
            {
                _1899 = _1893;
            }
            float4 _1969;
            switch (PixelUniforms.alphaStage[2].x)
            {
                case 2:
                {
                    _1969 = _1875;
                    break;
                }
                case 3:
                {
                    _1969 = _1899;
                    break;
                }
                case 4:
                {
                    _1969 = _1875 * _1899;
                    break;
                }
                case 5:
                {
                    _1969 = (_1875 * _1899) * 2.0;
                    break;
                }
                case 6:
                {
                    _1969 = (_1875 * _1899) * 4.0;
                    break;
                }
                case 7:
                {
                    _1969 = _1875 + _1899;
                    break;
                }
                case 8:
                {
                    _1969 = (_1875 + _1899) - float4(0.5);
                    break;
                }
                case 9:
                {
                    _1969 = ((_1875 + _1899) - float4(0.5)) * 2.0;
                    break;
                }
                case 10:
                {
                    _1969 = _1875 - _1899;
                    break;
                }
                case 11:
                {
                    _1969 = (_1875 + _1899) - (_1875 * _1899);
                    break;
                }
                case 12:
                {
                    _1969 = mix(_1899, _1875, float4(_424.w));
                    break;
                }
                case 13:
                {
                    _1969 = mix(_1899, _1875, float4(_1642.w));
                    break;
                }
                case 14:
                {
                    _1969 = mix(_1899, _1875, float4(PixelUniforms.textureFactor.w));
                    break;
                }
                case 15:
                {
                    _1969 = _1875 + (_1899 * (1.0 - _1642.w));
                    break;
                }
                case 16:
                {
                    _1969 = mix(_1899, _1875, float4(_1504.w));
                    break;
                }
                case 18:
                {
                    _1969 = float4(_133, _133, _133, _1875.w);
                    break;
                }
                case 19:
                {
                    _1969 = float4(_133, _133, _133, _1875.w);
                    break;
                }
                case 20:
                {
                    _1969 = float4(_133, _133, _133, _1875.w);
                    break;
                }
                case 21:
                {
                    _1969 = float4(_133, _133, _133, _1875.w);
                    break;
                }
                case 24:
                {
                    _1969 = float4(fast::clamp(dot(_1875.xyz - float3(0.5), _1899.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                    break;
                }
                default:
                {
                    _1969 = _1504;
                    break;
                }
            }
            _1971 = _1969.w;
        }
        else
        {
            _1971 = _1504.w;
        }
        _1977 = fast::clamp(float4(_1846.xyz, _1971), float4(0.0), float4(1.0));
    }
    else
    {
        _1977 = _1504;
    }
    float4 _1987;
    if (PixelUniforms.pixelFlags.y != 0)
    {
        float3 _1985 = fast::clamp(_1977.xyz + _425, float3(0.0), float3(1.0));
        _1987 = float4(_1985.x, _1985.y, _1985.z, _1977.w);
    }
    else
    {
        _1987 = _1977;
    }
    float _1989 = fwidth(_1987.w);
    float4 _2041;
    if (PixelUniforms.coverage.x != 0)
    {
        float _2036 = fast::clamp(((_1987.w - (float(PixelUniforms.pixelFlags.w) * 0.0039215688593685626983642578125)) / precise::max(_1989, 9.9999997473787516355514526367188e-05)) + 0.5, 0.0, 1.0);
        float4 _2037 = _1987;
        _2037.w = _2036;
        if (_2036 <= 0.0)
        {
            discard_fragment();
        }
        _2041 = _2037;
    }
    else
    {
        bool _2025;
        if (PixelUniforms.pixelFlags.z != 0)
        {
            int _2007 = int(floor((fast::clamp(_1987.w, 0.0, 1.0) * 255.0) + 0.5));
            bool _2023;
            switch (PixelUniforms.pixelFlags.z)
            {
                case 1:
                {
                    _2023 = false;
                    break;
                }
                case 2:
                {
                    _2023 = _2007 < PixelUniforms.pixelFlags.w;
                    break;
                }
                case 3:
                {
                    _2023 = _2007 == PixelUniforms.pixelFlags.w;
                    break;
                }
                case 4:
                {
                    _2023 = _2007 <= PixelUniforms.pixelFlags.w;
                    break;
                }
                case 5:
                {
                    _2023 = _2007 > PixelUniforms.pixelFlags.w;
                    break;
                }
                case 6:
                {
                    _2023 = _2007 != PixelUniforms.pixelFlags.w;
                    break;
                }
                case 7:
                {
                    _2023 = _2007 >= PixelUniforms.pixelFlags.w;
                    break;
                }
                default:
                {
                    _2023 = true;
                    break;
                }
            }
            _2025 = !_2023;
        }
        else
        {
            _2025 = false;
        }
        if (_2025)
        {
            discard_fragment();
        }
        _2041 = _1987;
    }
    if (PixelUniforms.dither.z != 0.0)
    {
        int _2051 = int(gl_FragCoord.y);
        int _2053 = (int(gl_FragCoord.x) & 7) ^ (_2051 & 7);
        float _2073 = (float(((((((_2053 & 1) << 5) | ((_2051 & 1) << 4)) | ((_2053 & 2) << 2)) | ((_2051 & 2) << 1)) | ((_2053 & 4) >> 1)) | ((_2051 & 4) >> 2)) + 0.5) * 0.015625;
        bool _2082;
        if ((isunordered(_2073, PixelUniforms.dither.x) || _2073 >= PixelUniforms.dither.x))
        {
            _2082 = _2073 >= PixelUniforms.dither.y;
        }
        else
        {
            _2082 = true;
        }
        if (_2082)
        {
            discard_fragment();
        }
    }
    float4 _2278;
    float _2279;
    if (PixelUniforms.shadow.x != 0)
    {
        float4 _2093 = float4(in.in_var_TEXCOORD5.xyz, 1.0);
        float _2102 = dot(_2093, PixelUniforms.shadowRows[2]);
        float3 _2103 = float3(dot(_2093, PixelUniforms.shadowRows[0]), dot(_2093, PixelUniforms.shadowRows[1]), _2102);
        float3 _2104 = cross(_146, _147);
        float _2105 = dot(_2104, _2104);
        float3 _2113;
        if (_2105 > 0.0)
        {
            _2113 = _2104 * (1.0 / sqrt(_2105));
        }
        else
        {
            _2113 = float3(0.0);
        }
        float3 _2119;
        if (dot(_2113, in.in_var_TEXCOORD5.xyz) > 0.0)
        {
            _2119 = -_2113;
        }
        else
        {
            _2119 = _2113;
        }
        float _2121 = dot(_2119, PixelUniforms.shadowRows[2].xyz);
        float _2130 = ((_2102 - ShadowUniforms.sun.y) * ShadowUniforms.sun.z) - ShadowUniforms.sun.w;
        int _2133 = int(ShadowUniforms.sun.x);
        float _2135;
        _2135 = 1.0;
        float _2136;
        for (int _2138 = 0; _2138 < _2133; _2135 = _2136, _2138++)
        {
            int _2151;
            if (_2138 < 32)
            {
                _2151 = PixelUniforms.shadow.y;
            }
            else
            {
                _2151 = PixelUniforms.shadow.z;
            }
            if (((_2151 >> (_2138 & 31)) & 1) == 0)
            {
                _2136 = _2135;
                continue;
            }
            float2 _2166 = (_2103.xy * ShadowUniforms.casterMap[_2138].xy) + ShadowUniforms.casterMap[_2138].zw;
            float _2167 = _2166.x;
            bool _2175;
            if ((isunordered(_2167, ShadowUniforms.casterTile[_2138].x) || _2167 >= ShadowUniforms.casterTile[_2138].x))
            {
                _2175 = _2166.y < ShadowUniforms.casterTile[_2138].y;
            }
            else
            {
                _2175 = true;
            }
            bool _2181;
            if (!_2175)
            {
                _2181 = _2167 > ShadowUniforms.casterTile[_2138].z;
            }
            else
            {
                _2181 = true;
            }
            bool _2188;
            if (!_2181)
            {
                _2188 = _2166.y > ShadowUniforms.casterTile[_2138].w;
            }
            else
            {
                _2188 = true;
            }
            if (_2188)
            {
                _2136 = _2135;
                continue;
            }
            float _2196 = (_2102 - ShadowUniforms.casterFade[_2138].x) * ShadowUniforms.casterFade[_2138].y;
            bool _2201;
            if ((isunordered(_2196, 0.0) || _2196 >= 0.0))
            {
                _2201 = _2196 > 1.0;
            }
            else
            {
                _2201 = true;
            }
            if (_2201)
            {
                _2136 = _2135;
                continue;
            }
            float2 _2209 = floor(_2166);
            float2 _2210 = _2166 - _2209;
            float _2212;
            _2212 = 0.0;
            float _2213;
            for (int _2215 = 0; _2215 < 4; _2212 = _2213, _2215++)
            {
                _2213 = _2212;
                float _2221;
                for (int _2223 = 0; _2223 < 4; _2213 = _2221, _2223++)
                {
                    float _2266;
                    if (texture3.read(uint2(int3(int2(_2209 + float2(float(_2223 - 1), float(_2215 - 1))), 0).xy), 0).x < _2130)
                    {
                        float _2247 = _2210.x;
                        float _2255;
                        if (_2223 == 0)
                        {
                            _2255 = 1.0 - _2247;
                        }
                        else
                        {
                            _2255 = (_2223 == 3) ? _2247 : 1.0;
                        }
                        float _2256 = _2210.y;
                        float _2264;
                        if (_2215 == 0)
                        {
                            _2264 = 1.0 - _2256;
                        }
                        else
                        {
                            _2264 = (_2215 == 3) ? _2256 : 1.0;
                        }
                        _2266 = _2255 * _2264;
                    }
                    else
                    {
                        _2266 = 0.0;
                    }
                    _2221 = _2213 + _2266;
                }
            }
            _2136 = precise::min(_2135, 1.0 - (((ShadowUniforms.casterFade[_2138].z * (1.0 - _2196)) * fast::clamp(((ShadowUniforms.casterFade[_2138].w - _2121) * 10.0) + 0.5, 0.0, 1.0)) * (_2212 * 0.111111111938953399658203125)));
        }
        float3 _2276 = _2041.xyz * _2135;
        _2278 = float4(_2276.x, _2276.y, _2276.z, _2041.w);
        _2279 = _2135;
    }
    else
    {
        _2278 = _2041;
        _2279 = 1.0;
    }
    bool _2288;
    if ((isunordered(PixelUniforms.water.x, 0.0) || PixelUniforms.water.x <= 0.0))
    {
        _2288 = PixelUniforms.waterFlags.w != 0;
    }
    else
    {
        _2288 = true;
    }
    float2 _2928;
    if (_2288)
    {
        uint _2314;
        uint _2315;
        if (_588)
        {
            uint2 _2311 = uint2(texture0.get_width(), texture0.get_height());
            _2314 = _2311.y;
            _2315 = _2311.x;
        }
        else
        {
            uint _2307;
            uint _2308;
            if (_1056)
            {
                uint2 _2304 = uint2(texture1.get_width(), texture1.get_height());
                _2307 = _2304.y;
                _2308 = _2304.x;
            }
            else
            {
                uint2 _2299 = uint2(texture2.get_width(), texture2.get_height());
                _2307 = _2299.y;
                _2308 = _2299.x;
            }
            _2314 = _2307;
            _2315 = _2308;
        }
        bool _2353;
        float2 _2320 = float2(1.0) / precise::max(float2(float(_2315), float(_2314)), float2(1.0));
        float4 _2520;
        do
        {
            bool _2328;
            if (_557)
            {
                _2328 = _554 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2328 = false;
            }
            float2 _2339;
            if (_2328)
            {
                _2339 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
            }
            else
            {
                _2339 = float2(0.0);
            }
            float2 _2348;
            float4 _2500;
            do
            {
                _2348 = _136[PixelUniforms.waterFlags.x].xy / float2((_136[PixelUniforms.waterFlags.x].w != 0.0) ? _136[PixelUniforms.waterFlags.x].w : 1.0);
                float2 _2349 = _2348 + (_551 + _2339);
                _2353 = (_617 & (1 << (PixelUniforms.waterFlags.x & 31))) != 0;
                if (_2353)
                {
                    uint _2379;
                    uint _2380;
                    if (_588)
                    {
                        uint2 _2376 = uint2(texture0.get_width(), texture0.get_height());
                        _2379 = _2376.y;
                        _2380 = _2376.x;
                    }
                    else
                    {
                        uint _2372;
                        uint _2373;
                        if (_1056)
                        {
                            uint2 _2369 = uint2(texture1.get_width(), texture1.get_height());
                            _2372 = _2369.y;
                            _2373 = _2369.x;
                        }
                        else
                        {
                            uint2 _2364 = uint2(texture2.get_width(), texture2.get_height());
                            _2372 = _2364.y;
                            _2373 = _2364.x;
                        }
                        _2379 = _2372;
                        _2380 = _2373;
                    }
                    float2 _2383 = float2(float(_2380), float(_2379));
                    float2 _2385 = (_2349 * _2383) - float2(0.5);
                    float2 _2386 = fract(_2385);
                    float2 _2387 = _2385 - _2386;
                    float2 _2388 = _2386 * _2386;
                    float2 _2389 = _2388 * _2386;
                    float2 _2390 = _2386 * 3.0;
                    float2 _2392 = _2388 * 3.0;
                    float2 _2398 = _2389 * 3.0;
                    float2 _2400 = ((float2(4.0) - (_2388 * 6.0)) + _2398) * float2(0.16666667163372039794921875);
                    float2 _2405 = _2389 * float2(0.16666667163372039794921875);
                    float2 _2406 = ((((float2(1.0) - _2390) + _2392) - _2389) * float2(0.16666667163372039794921875)) + _2400;
                    float2 _2407 = ((((float2(1.0) + _2390) + _2392) - _2398) * float2(0.16666667163372039794921875)) + _2405;
                    float2 _2411 = ((_2387 - float2(0.5)) + (_2400 / _2406)) / _2383;
                    float2 _2415 = ((_2387 + float2(1.5)) + (_2405 / _2407)) / _2383;
                    float4 _2430;
                    do
                    {
                        if (_588)
                        {
                            _2430 = texture0.sample(texture0Smplr, _2411);
                            break;
                        }
                        if (_1056)
                        {
                            _2430 = texture1.sample(texture1Smplr, _2411);
                            break;
                        }
                        _2430 = texture2.sample(texture2Smplr, _2411);
                        break;
                    } while(false);
                    float _2431 = _2406.x;
                    float2 _2434 = float2(_2415.x, _2411.y);
                    float4 _2447;
                    do
                    {
                        if (_588)
                        {
                            _2447 = texture0.sample(texture0Smplr, _2434);
                            break;
                        }
                        if (_1056)
                        {
                            _2447 = texture1.sample(texture1Smplr, _2434);
                            break;
                        }
                        _2447 = texture2.sample(texture2Smplr, _2434);
                        break;
                    } while(false);
                    float _2448 = _2407.x;
                    float2 _2454 = float2(_2411.x, _2415.y);
                    float4 _2467;
                    do
                    {
                        if (_588)
                        {
                            _2467 = texture0.sample(texture0Smplr, _2454);
                            break;
                        }
                        if (_1056)
                        {
                            _2467 = texture1.sample(texture1Smplr, _2454);
                            break;
                        }
                        _2467 = texture2.sample(texture2Smplr, _2454);
                        break;
                    } while(false);
                    float4 _2481;
                    do
                    {
                        if (_588)
                        {
                            _2481 = texture0.sample(texture0Smplr, _2415);
                            break;
                        }
                        if (_1056)
                        {
                            _2481 = texture1.sample(texture1Smplr, _2415);
                            break;
                        }
                        _2481 = texture2.sample(texture2Smplr, _2415);
                        break;
                    } while(false);
                    _2500 = (((_2430 * _2431) + (_2447 * _2448)) * _2406.y) + (((_2467 * _2431) + (_2481 * _2448)) * _2407.y);
                    break;
                }
                float4 _2499;
                do
                {
                    if (_588)
                    {
                        _2499 = texture0.sample(texture0Smplr, _2349);
                        break;
                    }
                    if (_1056)
                    {
                        _2499 = texture1.sample(texture1Smplr, _2349);
                        break;
                    }
                    _2499 = texture2.sample(texture2Smplr, _2349);
                    break;
                } while(false);
                _2500 = _2499;
                break;
            } while(false);
            bool _2504;
            if (_557)
            {
                _2504 = _554 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2504 = false;
            }
            if (_2504)
            {
                _2520 = mix(_2500, texture4.sample(texture4Smplr, ((_2348 + _551) + (PixelUniforms.waterDrift.xy * (1.0 - PixelUniforms.waterFrame.x)))), float4(PixelUniforms.waterFrame.x));
                break;
            }
            _2520 = _2500;
            break;
        } while(false);
        float _2522 = dot(_2520.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625));
        float2 _2527 = _551 + float2(2.0 * _2320.x, 0.0);
        float4 _2721;
        do
        {
            bool _2533;
            if (_557)
            {
                _2533 = _554 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2533 = false;
            }
            float2 _2544;
            if (_2533)
            {
                _2544 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
            }
            else
            {
                _2544 = float2(0.0);
            }
            float2 _2553;
            float4 _2701;
            do
            {
                _2553 = _136[PixelUniforms.waterFlags.x].xy / float2((_136[PixelUniforms.waterFlags.x].w != 0.0) ? _136[PixelUniforms.waterFlags.x].w : 1.0);
                float2 _2554 = _2553 + (_2527 + _2544);
                if (_2353)
                {
                    uint _2580;
                    uint _2581;
                    if (_588)
                    {
                        uint2 _2577 = uint2(texture0.get_width(), texture0.get_height());
                        _2580 = _2577.y;
                        _2581 = _2577.x;
                    }
                    else
                    {
                        uint _2573;
                        uint _2574;
                        if (_1056)
                        {
                            uint2 _2570 = uint2(texture1.get_width(), texture1.get_height());
                            _2573 = _2570.y;
                            _2574 = _2570.x;
                        }
                        else
                        {
                            uint2 _2565 = uint2(texture2.get_width(), texture2.get_height());
                            _2573 = _2565.y;
                            _2574 = _2565.x;
                        }
                        _2580 = _2573;
                        _2581 = _2574;
                    }
                    float2 _2584 = float2(float(_2581), float(_2580));
                    float2 _2586 = (_2554 * _2584) - float2(0.5);
                    float2 _2587 = fract(_2586);
                    float2 _2588 = _2586 - _2587;
                    float2 _2589 = _2587 * _2587;
                    float2 _2590 = _2589 * _2587;
                    float2 _2591 = _2587 * 3.0;
                    float2 _2593 = _2589 * 3.0;
                    float2 _2599 = _2590 * 3.0;
                    float2 _2601 = ((float2(4.0) - (_2589 * 6.0)) + _2599) * float2(0.16666667163372039794921875);
                    float2 _2606 = _2590 * float2(0.16666667163372039794921875);
                    float2 _2607 = ((((float2(1.0) - _2591) + _2593) - _2590) * float2(0.16666667163372039794921875)) + _2601;
                    float2 _2608 = ((((float2(1.0) + _2591) + _2593) - _2599) * float2(0.16666667163372039794921875)) + _2606;
                    float2 _2612 = ((_2588 - float2(0.5)) + (_2601 / _2607)) / _2584;
                    float2 _2616 = ((_2588 + float2(1.5)) + (_2606 / _2608)) / _2584;
                    float4 _2631;
                    do
                    {
                        if (_588)
                        {
                            _2631 = texture0.sample(texture0Smplr, _2612);
                            break;
                        }
                        if (_1056)
                        {
                            _2631 = texture1.sample(texture1Smplr, _2612);
                            break;
                        }
                        _2631 = texture2.sample(texture2Smplr, _2612);
                        break;
                    } while(false);
                    float _2632 = _2607.x;
                    float2 _2635 = float2(_2616.x, _2612.y);
                    float4 _2648;
                    do
                    {
                        if (_588)
                        {
                            _2648 = texture0.sample(texture0Smplr, _2635);
                            break;
                        }
                        if (_1056)
                        {
                            _2648 = texture1.sample(texture1Smplr, _2635);
                            break;
                        }
                        _2648 = texture2.sample(texture2Smplr, _2635);
                        break;
                    } while(false);
                    float _2649 = _2608.x;
                    float2 _2655 = float2(_2612.x, _2616.y);
                    float4 _2668;
                    do
                    {
                        if (_588)
                        {
                            _2668 = texture0.sample(texture0Smplr, _2655);
                            break;
                        }
                        if (_1056)
                        {
                            _2668 = texture1.sample(texture1Smplr, _2655);
                            break;
                        }
                        _2668 = texture2.sample(texture2Smplr, _2655);
                        break;
                    } while(false);
                    float4 _2682;
                    do
                    {
                        if (_588)
                        {
                            _2682 = texture0.sample(texture0Smplr, _2616);
                            break;
                        }
                        if (_1056)
                        {
                            _2682 = texture1.sample(texture1Smplr, _2616);
                            break;
                        }
                        _2682 = texture2.sample(texture2Smplr, _2616);
                        break;
                    } while(false);
                    _2701 = (((_2631 * _2632) + (_2648 * _2649)) * _2607.y) + (((_2668 * _2632) + (_2682 * _2649)) * _2608.y);
                    break;
                }
                float4 _2700;
                do
                {
                    if (_588)
                    {
                        _2700 = texture0.sample(texture0Smplr, _2554);
                        break;
                    }
                    if (_1056)
                    {
                        _2700 = texture1.sample(texture1Smplr, _2554);
                        break;
                    }
                    _2700 = texture2.sample(texture2Smplr, _2554);
                    break;
                } while(false);
                _2701 = _2700;
                break;
            } while(false);
            bool _2705;
            if (_557)
            {
                _2705 = _554 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2705 = false;
            }
            if (_2705)
            {
                _2721 = mix(_2701, texture4.sample(texture4Smplr, ((_2553 + _2527) + (PixelUniforms.waterDrift.xy * (1.0 - PixelUniforms.waterFrame.x)))), float4(PixelUniforms.waterFrame.x));
                break;
            }
            _2721 = _2701;
            break;
        } while(false);
        float2 _2728 = _551 + float2(0.0, 2.0 * _2320.y);
        float4 _2922;
        do
        {
            bool _2734;
            if (_557)
            {
                _2734 = _554 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2734 = false;
            }
            float2 _2745;
            if (_2734)
            {
                _2745 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
            }
            else
            {
                _2745 = float2(0.0);
            }
            float2 _2754;
            float4 _2902;
            do
            {
                _2754 = _136[PixelUniforms.waterFlags.x].xy / float2((_136[PixelUniforms.waterFlags.x].w != 0.0) ? _136[PixelUniforms.waterFlags.x].w : 1.0);
                float2 _2755 = _2754 + (_2728 + _2745);
                if (_2353)
                {
                    uint _2781;
                    uint _2782;
                    if (_588)
                    {
                        uint2 _2778 = uint2(texture0.get_width(), texture0.get_height());
                        _2781 = _2778.y;
                        _2782 = _2778.x;
                    }
                    else
                    {
                        uint _2774;
                        uint _2775;
                        if (_1056)
                        {
                            uint2 _2771 = uint2(texture1.get_width(), texture1.get_height());
                            _2774 = _2771.y;
                            _2775 = _2771.x;
                        }
                        else
                        {
                            uint2 _2766 = uint2(texture2.get_width(), texture2.get_height());
                            _2774 = _2766.y;
                            _2775 = _2766.x;
                        }
                        _2781 = _2774;
                        _2782 = _2775;
                    }
                    float2 _2785 = float2(float(_2782), float(_2781));
                    float2 _2787 = (_2755 * _2785) - float2(0.5);
                    float2 _2788 = fract(_2787);
                    float2 _2789 = _2787 - _2788;
                    float2 _2790 = _2788 * _2788;
                    float2 _2791 = _2790 * _2788;
                    float2 _2792 = _2788 * 3.0;
                    float2 _2794 = _2790 * 3.0;
                    float2 _2800 = _2791 * 3.0;
                    float2 _2802 = ((float2(4.0) - (_2790 * 6.0)) + _2800) * float2(0.16666667163372039794921875);
                    float2 _2807 = _2791 * float2(0.16666667163372039794921875);
                    float2 _2808 = ((((float2(1.0) - _2792) + _2794) - _2791) * float2(0.16666667163372039794921875)) + _2802;
                    float2 _2809 = ((((float2(1.0) + _2792) + _2794) - _2800) * float2(0.16666667163372039794921875)) + _2807;
                    float2 _2813 = ((_2789 - float2(0.5)) + (_2802 / _2808)) / _2785;
                    float2 _2817 = ((_2789 + float2(1.5)) + (_2807 / _2809)) / _2785;
                    float4 _2832;
                    do
                    {
                        if (_588)
                        {
                            _2832 = texture0.sample(texture0Smplr, _2813);
                            break;
                        }
                        if (_1056)
                        {
                            _2832 = texture1.sample(texture1Smplr, _2813);
                            break;
                        }
                        _2832 = texture2.sample(texture2Smplr, _2813);
                        break;
                    } while(false);
                    float _2833 = _2808.x;
                    float2 _2836 = float2(_2817.x, _2813.y);
                    float4 _2849;
                    do
                    {
                        if (_588)
                        {
                            _2849 = texture0.sample(texture0Smplr, _2836);
                            break;
                        }
                        if (_1056)
                        {
                            _2849 = texture1.sample(texture1Smplr, _2836);
                            break;
                        }
                        _2849 = texture2.sample(texture2Smplr, _2836);
                        break;
                    } while(false);
                    float _2850 = _2809.x;
                    float2 _2856 = float2(_2813.x, _2817.y);
                    float4 _2869;
                    do
                    {
                        if (_588)
                        {
                            _2869 = texture0.sample(texture0Smplr, _2856);
                            break;
                        }
                        if (_1056)
                        {
                            _2869 = texture1.sample(texture1Smplr, _2856);
                            break;
                        }
                        _2869 = texture2.sample(texture2Smplr, _2856);
                        break;
                    } while(false);
                    float4 _2883;
                    do
                    {
                        if (_588)
                        {
                            _2883 = texture0.sample(texture0Smplr, _2817);
                            break;
                        }
                        if (_1056)
                        {
                            _2883 = texture1.sample(texture1Smplr, _2817);
                            break;
                        }
                        _2883 = texture2.sample(texture2Smplr, _2817);
                        break;
                    } while(false);
                    _2902 = (((_2832 * _2833) + (_2849 * _2850)) * _2808.y) + (((_2869 * _2833) + (_2883 * _2850)) * _2809.y);
                    break;
                }
                float4 _2901;
                do
                {
                    if (_588)
                    {
                        _2901 = texture0.sample(texture0Smplr, _2755);
                        break;
                    }
                    if (_1056)
                    {
                        _2901 = texture1.sample(texture1Smplr, _2755);
                        break;
                    }
                    _2901 = texture2.sample(texture2Smplr, _2755);
                    break;
                } while(false);
                _2902 = _2901;
                break;
            } while(false);
            bool _2906;
            if (_557)
            {
                _2906 = _554 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2906 = false;
            }
            if (_2906)
            {
                _2922 = mix(_2902, texture4.sample(texture4Smplr, ((_2754 + _2728) + (PixelUniforms.waterDrift.xy * (1.0 - PixelUniforms.waterFrame.x)))), float4(PixelUniforms.waterFrame.x));
                break;
            }
            _2922 = _2902;
            break;
        } while(false);
        _2928 = float2(dot(_2721.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)) - _2522, dot(_2922.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)) - _2522);
    }
    else
    {
        _2928 = float2(0.0);
    }
    float4 _3045;
    if (PixelUniforms.waterFlags.w != 0)
    {
        float2 _2941 = _136[PixelUniforms.waterFlags.x].xy / float2((_136[PixelUniforms.waterFlags.x].w != 0.0) ? _136[PixelUniforms.waterFlags.x].w : 1.0);
        float2 _2942 = dfdx(_2941);
        float2 _2943 = dfdy(_2941);
        float3 _2947 = cross(_147, PixelUniforms.waterUp.xyz);
        float3 _2948 = cross(PixelUniforms.waterUp.xyz, _146);
        float _2949 = dot(_146, _2947);
        float3 _3007;
        if (abs(_2949) > 9.9999999600419720025001879548654e-13)
        {
            float3 _2959 = float3(_2949);
            uint _2990;
            uint _2991;
            if (_588)
            {
                uint2 _2987 = uint2(texture0.get_width(), texture0.get_height());
                _2990 = _2987.y;
                _2991 = _2987.x;
            }
            else
            {
                uint _2983;
                uint _2984;
                if (_1056)
                {
                    uint2 _2980 = uint2(texture1.get_width(), texture1.get_height());
                    _2983 = _2980.y;
                    _2984 = _2980.x;
                }
                else
                {
                    uint2 _2975 = uint2(texture2.get_width(), texture2.get_height());
                    _2983 = _2975.y;
                    _2984 = _2975.x;
                }
                _2990 = _2983;
                _2991 = _2984;
            }
            float2 _2998 = _2928 / ((float2(1.0) / precise::max(float2(float(_2991), float(_2990)), float2(1.0))) * 2.0);
            _3007 = (((((_2947 * _2942.x) + (_2948 * _2943.x)) / _2959) * _2998.x) + ((((_2947 * _2942.y) + (_2948 * _2943.y)) / _2959) * _2998.y)) * PixelUniforms.waterWave.z;
        }
        else
        {
            _3007 = float3(0.0);
        }
        float3 _3009 = fast::normalize(PixelUniforms.waterUp.xyz - _3007);
        float3 _3011 = fast::normalize(-in.in_var_TEXCOORD5.xyz);
        float3 _3016 = fast::normalize(PixelUniforms.waterSun.xyz + _3011);
        float3 _3043 = fast::clamp(_2278.xyz + (PixelUniforms.waterSunColor.xyz * ((((powr(fast::clamp(dot(_3009, _3016), 0.0, 1.0), PixelUniforms.waterWave.w) * (0.0199999995529651641845703125 + (0.980000019073486328125 * powr(1.0 - fast::clamp(dot(_3016, _3011), 0.0, 1.0), 5.0)))) * fast::clamp(dot(_3009, PixelUniforms.waterSun.xyz) * 4.0, 0.0, 1.0)) * PixelUniforms.waterSun.w) * _2279)), float3(0.0), float3(1.0));
        _3045 = float4(_3043.x, _3043.y, _3043.z, _2278.w);
    }
    else
    {
        _3045 = _2278;
    }
    float4 _3061;
    if (PixelUniforms.pixelFlags.x != 0)
    {
        float3 _3059 = mix(PixelUniforms.fogColor.xyz, _3045.xyz, float3(fast::clamp(in.in_var_TEXCOORD1.w, 0.0, 1.0)));
        _3061 = float4(_3059.x, _3059.y, _3059.z, _3045.w);
    }
    else
    {
        _3061 = _3045;
    }
    float4 _3125;
    if (PixelUniforms.water.x > 0.0)
    {
        float4 _3079 = texture2.sample(texture2Smplr, ((gl_FragCoord.xy * PixelUniforms.water.yz) + (_2928 * (PixelUniforms.water.w / precise::max(in.in_var_TEXCOORD5.z, 1.0)))));
        float3 _3080 = _3079.xyz;
        float _3093 = (0.0199999995529651641845703125 + (0.980000019073486328125 * powr(1.0 - fast::clamp(abs(dot(PixelUniforms.waterPlane.xyz, fast::normalize(-in.in_var_TEXCOORD5.xyz))), 0.0, 1.0), 5.0))) * PixelUniforms.water.x;
        float4 _3124;
        if (PixelUniforms.waterFlags.y != 0)
        {
            float _3107 = (_3061.w + _3093) - (_3061.w * _3093);
            float3 _3121;
            if (_3107 > 0.0)
            {
                _3121 = ((_3061.xyz * (_3061.w * (1.0 - _3093))) + (_3080 * _3093)) / float3(_3107);
            }
            else
            {
                _3121 = _3061.xyz;
            }
            float4 _3122 = float4(_3121.x, _3121.y, _3121.z, _3061.w);
            _3122.w = _3107;
            _3124 = _3122;
        }
        else
        {
            float3 _3102 = mix(_3061.xyz, _3080, float3(_3093));
            _3124 = float4(_3102.x, _3102.y, _3102.z, _3061.w);
        }
        _3125 = _3124;
    }
    else
    {
        _3125 = _3061;
    }
    float4 _3183;
    if (PixelUniforms.coverage.z != 0)
    {
        float _3155 = fast::clamp(((PixelUniforms.soft.y / (texture3.read(uint2(int3(int2(gl_FragCoord.xy), 0).xy), 0).x - PixelUniforms.soft.x)) - (PixelUniforms.soft.y / (gl_FragCoord.z - PixelUniforms.soft.x))) * PixelUniforms.soft.z, 0.0, 1.0);
        float4 _3182;
        if (PixelUniforms.coverage.z == 1)
        {
            float4 _3181 = _3125;
            _3181.w = _3125.w * _3155;
            _3182 = _3181;
        }
        else
        {
            float4 _3178;
            if (PixelUniforms.coverage.z == 2)
            {
                _3178 = _3125 * _3155;
            }
            else
            {
                float4 _3176;
                if (PixelUniforms.coverage.z == 3)
                {
                    float3 _3174 = mix(float3(1.0), _3125.xyz, float3(_3155));
                    _3176 = float4(_3174.x, _3174.y, _3174.z, _3125.w);
                }
                else
                {
                    float3 _3170 = mix(float3(0.5), _3125.xyz, float3(_3155));
                    _3176 = float4(_3170.x, _3170.y, _3170.z, _3125.w);
                }
                _3178 = _3176;
            }
            _3182 = _3178;
        }
        _3183 = _3182;
    }
    else
    {
        _3183 = _3125;
    }
    out.out_var_SV_Target = _3183;
    return out;
}

