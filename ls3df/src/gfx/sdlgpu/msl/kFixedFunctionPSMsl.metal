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

// Implementation of the GLSL findLSB() function
template<typename T>
inline T spvFindLSB(T x)
{
    return select(ctz(x), T(-1), x == T(0));
}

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
    int4 surfaceMaps;
};

struct type_ShadowUniforms
{
    float4 sun;
    float4 casterMap[64];
    float4 casterTile[64];
    float4 casterFade[64];
    float4 sliceScale;
    float4 sliceOffset;
    int4 slicesXY[24];
    int4 slicesZ[24];
};

constant float _138 = {};
constant float _140 = {};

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

fragment PSMain_out PSMain(PSMain_in in [[stage_in]], constant type_PixelUniforms& PixelUniforms [[buffer(0)]], constant type_LightingUniforms& LightingUniforms [[buffer(1)]], constant type_ShadowUniforms& ShadowUniforms [[buffer(2)]], texture2d<float> texture0 [[texture(0)]], texture2d<float> texture1 [[texture(1)]], texture2d<float> texture2 [[texture(2)]], texture2d<float> texture3 [[texture(3)]], texture2d<float> texture4 [[texture(4)]], texture2d<float> texture5 [[texture(5)]], texture2d<float> texture6 [[texture(6)]], sampler texture0Smplr [[sampler(0)]], sampler texture1Smplr [[sampler(1)]], sampler texture2Smplr [[sampler(2)]], sampler texture3Smplr [[sampler(3)]], sampler texture4Smplr [[sampler(4)]], sampler texture5Smplr [[sampler(5)]], sampler texture6Smplr [[sampler(6)]], float4 gl_FragCoord [[position]])
{
    PSMain_out out = {};
    float3 _153 = dfdx(in.in_var_TEXCOORD5.xyz);
    float3 _154 = dfdy(in.in_var_TEXCOORD5.xyz);
    float4 _571;
    float3 _572;
    if (PixelUniforms.coverage.w != 0)
    {
        float3 _171;
        if (dot(in.in_var_TEXCOORD6.xyz, in.in_var_TEXCOORD6.xyz) > 0.0)
        {
            _171 = fast::normalize(in.in_var_TEXCOORD6.xyz) * in.in_var_TEXCOORD6.w;
        }
        else
        {
            _171 = float3(0.0);
        }
        float4 _269;
        float3 _270;
        if ((PixelUniforms.surfaceMaps.x | PixelUniforms.surfaceMaps.y) != 0)
        {
            float2 _186 = in.in_var_TEXCOORD2.xy / float2((in.in_var_TEXCOORD2.w != 0.0) ? in.in_var_TEXCOORD2.w : 1.0);
            bool _192;
            if (PixelUniforms.surfaceMaps.x != 0)
            {
                _192 = dot(_171, _171) > 0.0;
            }
            else
            {
                _192 = false;
            }
            float3 _247;
            if (_192)
            {
                float3 _195 = fast::normalize(in.in_var_TEXCOORD6.xyz);
                float3 _243;
                do
                {
                    float2 _198 = dfdx(_186);
                    float2 _199 = dfdy(_186);
                    float4 _201 = texture5.sample(texture5Smplr, _186);
                    float2 _204 = (_201.xy * 2.0) - float2(1.0);
                    float3 _205 = cross(_154, _195);
                    float3 _206 = cross(_195, _153);
                    float _209 = (dot(_153, _205) < 0.0) ? (-1.0) : 1.0;
                    float3 _215 = ((_205 * _198.x) + (_206 * _199.x)) * _209;
                    float3 _221 = ((_205 * _198.y) + (_206 * _199.y)) * _209;
                    float _224 = precise::max(dot(_215, _215), dot(_221, _221));
                    if (_224 <= 0.0)
                    {
                        _243 = _195;
                        break;
                    }
                    _243 = fast::normalize((((_215 * _204.x) + (_221 * _204.y)) * (1.0 / sqrt(_224))) + (_195 * sqrt(fast::clamp(1.0 - dot(_204, _204), 0.0, 1.0))));
                    break;
                } while(false);
                _247 = _243 * in.in_var_TEXCOORD6.w;
            }
            else
            {
                _247 = _171;
            }
            float4 _268;
            if (PixelUniforms.surfaceMaps.y != 0)
            {
                float4 _252 = texture6.sample(texture6Smplr, _186);
                float4 _267;
                if (PixelUniforms.surfaceMaps.y == 2)
                {
                    float4 _266 = _252;
                    _266.w = exp2(1.0 + (10.0 * _252.w));
                    _267 = _266;
                }
                else
                {
                    float4 _261 = _252;
                    _261.w = (LightingUniforms.lighting.materialPower.x > 1.0) ? LightingUniforms.lighting.materialPower.x : 32.0;
                    _267 = _261;
                }
                _268 = _267;
            }
            else
            {
                _268 = float4(0.0);
            }
            _269 = _268;
            _270 = _247;
        }
        else
        {
            _269 = float4(0.0);
            _270 = _171;
        }
        float4 _276 = float4(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD5.w);
        float4 _301;
        do
        {
            bool _290;
            if (LightingUniforms.lighting.materialSource.x == 1)
            {
                _290 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
            }
            else
            {
                _290 = false;
            }
            if (_290)
            {
                _301 = in.in_var_TEXCOORD0;
                break;
            }
            bool _298;
            if (LightingUniforms.lighting.materialSource.x == 2)
            {
                _298 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
            }
            else
            {
                _298 = false;
            }
            if (_298)
            {
                _301 = _276;
                break;
            }
            _301 = LightingUniforms.lighting.materialDiffuse;
            break;
        } while(false);
        float4 _324;
        do
        {
            bool _313;
            if (LightingUniforms.lighting.materialSource.y == 1)
            {
                _313 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
            }
            else
            {
                _313 = false;
            }
            if (_313)
            {
                _324 = in.in_var_TEXCOORD0;
                break;
            }
            bool _321;
            if (LightingUniforms.lighting.materialSource.y == 2)
            {
                _321 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
            }
            else
            {
                _321 = false;
            }
            if (_321)
            {
                _324 = _276;
                break;
            }
            _324 = LightingUniforms.lighting.materialSpecular;
            break;
        } while(false);
        float4 _347;
        do
        {
            bool _336;
            if (LightingUniforms.lighting.materialSource.z == 1)
            {
                _336 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
            }
            else
            {
                _336 = false;
            }
            if (_336)
            {
                _347 = in.in_var_TEXCOORD0;
                break;
            }
            bool _344;
            if (LightingUniforms.lighting.materialSource.z == 2)
            {
                _344 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
            }
            else
            {
                _344 = false;
            }
            if (_344)
            {
                _347 = _276;
                break;
            }
            _347 = LightingUniforms.lighting.materialAmbient;
            break;
        } while(false);
        float4 _370;
        do
        {
            bool _359;
            if (LightingUniforms.lighting.materialSource.w == 1)
            {
                _359 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
            }
            else
            {
                _359 = false;
            }
            if (_359)
            {
                _370 = in.in_var_TEXCOORD0;
                break;
            }
            bool _367;
            if (LightingUniforms.lighting.materialSource.w == 2)
            {
                _367 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
            }
            else
            {
                _367 = false;
            }
            if (_367)
            {
                _370 = _276;
                break;
            }
            _370 = LightingUniforms.lighting.materialEmissive;
            break;
        } while(false);
        float3 _375;
        float3 _378;
        float3 _380;
        _375 = float3(0.0);
        _378 = float3(0.0);
        _380 = LightingUniforms.lighting.globalAmbient.xyz;
        float3 _381;
        float3 _376;
        float3 _379;
        for (int _382 = 0; _382 < LightingUniforms.lighting.lightCount.x; _375 = _376, _378 = _379, _380 = _381, _382++)
        {
            int _404 = int(LightingUniforms.lighting.lights[_382].att2_cosTheta_cosPhi_type.w);
            float3 _463;
            float _464;
            if (_404 == 3)
            {
                _463 = -LightingUniforms.lighting.lights[_382].direction.xyz;
                _464 = 1.0;
            }
            else
            {
                float3 _410 = LightingUniforms.lighting.lights[_382].position.xyz - in.in_var_TEXCOORD5.xyz;
                float _411 = length(_410);
                float3 _414 = _410 / float3(precise::max(_411, 9.9999996826552253889678874634872e-21));
                float _434;
                if (_411 > LightingUniforms.lighting.lights[_382].range_falloff_att0_att1.x)
                {
                    _434 = 0.0;
                }
                else
                {
                    float _427 = (LightingUniforms.lighting.lights[_382].range_falloff_att0_att1.z + (LightingUniforms.lighting.lights[_382].range_falloff_att0_att1.w * _411)) + ((LightingUniforms.lighting.lights[_382].att2_cosTheta_cosPhi_type.x * _411) * _411);
                    float _433;
                    if (_427 > 0.0)
                    {
                        _433 = 1.0 / _427;
                    }
                    else
                    {
                        _433 = 1.0;
                    }
                    _434 = _433;
                }
                float _460;
                if (_404 == 2)
                {
                    float _440 = dot(-_414, LightingUniforms.lighting.lights[_382].direction.xyz);
                    float _458;
                    if (_440 > LightingUniforms.lighting.lights[_382].att2_cosTheta_cosPhi_type.y)
                    {
                        _458 = 1.0;
                    }
                    else
                    {
                        float _457;
                        if (_440 <= LightingUniforms.lighting.lights[_382].att2_cosTheta_cosPhi_type.z)
                        {
                            _457 = 0.0;
                        }
                        else
                        {
                            _457 = powr(fast::clamp((_440 - LightingUniforms.lighting.lights[_382].att2_cosTheta_cosPhi_type.z) / (LightingUniforms.lighting.lights[_382].att2_cosTheta_cosPhi_type.y - LightingUniforms.lighting.lights[_382].att2_cosTheta_cosPhi_type.z), 0.0, 1.0), LightingUniforms.lighting.lights[_382].range_falloff_att0_att1.y);
                        }
                        _458 = _457;
                    }
                    _460 = _434 * _458;
                }
                else
                {
                    _460 = _434;
                }
                _463 = _414;
                _464 = _460;
            }
            _381 = _380 + (LightingUniforms.lighting.lights[_382].ambient.xyz * _464);
            float _467 = dot(_270, _463);
            if (_467 > 0.0)
            {
                float3 _527;
                if (_269.w > 0.0)
                {
                    float _518 = dot(fast::normalize(_270), fast::normalize(fast::normalize(-in.in_var_TEXCOORD5.xyz) + _463));
                    float3 _526;
                    if (_518 > 0.0)
                    {
                        _526 = _375 + (LightingUniforms.lighting.lights[_382].diffuse.xyz * (powr(_518, _269.w) * _464));
                    }
                    else
                    {
                        _526 = _375;
                    }
                    _527 = _526;
                }
                else
                {
                    float3 _512;
                    if ((LightingUniforms.lighting.lightCount.y & 32) != 0)
                    {
                        float3 _491;
                        if ((LightingUniforms.lighting.lightCount.y & 16) != 0)
                        {
                            _491 = fast::normalize(-in.in_var_TEXCOORD5.xyz);
                        }
                        else
                        {
                            _491 = float3(0.0, 0.0, -1.0);
                        }
                        float _494 = dot(_270, fast::normalize(_491 + _463));
                        bool _501;
                        if (_494 > 0.0)
                        {
                            _501 = LightingUniforms.lighting.materialPower.x > 0.0;
                        }
                        else
                        {
                            _501 = false;
                        }
                        float3 _511;
                        if (_501)
                        {
                            _511 = _375 + (LightingUniforms.lighting.lights[_382].specular.xyz * (powr(_494, LightingUniforms.lighting.materialPower.x) * _464));
                        }
                        else
                        {
                            _511 = _375;
                        }
                        _512 = _511;
                    }
                    else
                    {
                        _512 = _375;
                    }
                    _527 = _512;
                }
                _376 = _527;
                _379 = _378 + (LightingUniforms.lighting.lights[_382].diffuse.xyz * (_467 * _464));
            }
            else
            {
                _376 = _375;
                _379 = _378;
            }
        }
        float4 _569;
        if (_269.w > 0.0)
        {
            _569 = float4(fast::clamp((_269.xyz * _375) * (2.0 * fast::clamp(precise::max(_301.x, precise::max(_301.y, _301.z)), 0.0, 1.0)), float3(0.0), float3(1.0)), 0.0);
        }
        else
        {
            _569 = float4(fast::clamp(_324.xyz * _375, float3(0.0), float3(1.0)), 0.0);
        }
        _571 = float4(fast::clamp(((_347.xyz * _380) + (_301.xyz * _378)) + _370.xyz, float3(0.0), float3(1.0)), fast::clamp(_301.w, 0.0, 1.0));
        _572 = _569.xyz;
    }
    else
    {
        _571 = in.in_var_TEXCOORD0;
        _572 = in.in_var_TEXCOORD1.xyz;
    }
    float4 _576 = float4(_572, 1.0);
    spvUnsafeArray<float4, 3> _143;
    _143[0] = in.in_var_TEXCOORD2;
    _143[1] = in.in_var_TEXCOORD3;
    _143[2] = in.in_var_TEXCOORD4;
    float2 _698;
    if (PixelUniforms.waterFlags.z != 0)
    {
        bool _587 = PixelUniforms.waterFlags.x == 0;
        uint _612;
        uint _613;
        if (_587)
        {
            uint2 _609 = uint2(texture0.get_width(), texture0.get_height());
            _612 = _609.y;
            _613 = _609.x;
        }
        else
        {
            uint _605;
            uint _606;
            if (PixelUniforms.waterFlags.x == 1)
            {
                uint2 _602 = uint2(texture1.get_width(), texture1.get_height());
                _605 = _602.y;
                _606 = _602.x;
            }
            else
            {
                uint2 _597 = uint2(texture2.get_width(), texture2.get_height());
                _605 = _597.y;
                _606 = _597.x;
            }
            _612 = _605;
            _613 = _606;
        }
        float2 _618 = float2(1.0) / precise::max(float2(float(_613), float(_612)), float2(1.0));
        float2 _633 = ((_143[PixelUniforms.waterFlags.x].xy / float2((_143[PixelUniforms.waterFlags.x].w != 0.0) ? _143[PixelUniforms.waterFlags.x].w : 1.0)) * PixelUniforms.waterWave.x) + PixelUniforms.waterMotion.zw;
        float4 _647;
        do
        {
            if (_587)
            {
                _647 = texture0.sample(texture0Smplr, _633);
                break;
            }
            if (PixelUniforms.waterFlags.x == 1)
            {
                _647 = texture1.sample(texture1Smplr, _633);
                break;
            }
            _647 = texture2.sample(texture2Smplr, _633);
            break;
        } while(false);
        float _649 = dot(_647.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625));
        float2 _653 = _633 + float2(2.0 * _618.x, 0.0);
        float4 _667;
        do
        {
            if (_587)
            {
                _667 = texture0.sample(texture0Smplr, _653);
                break;
            }
            if (PixelUniforms.waterFlags.x == 1)
            {
                _667 = texture1.sample(texture1Smplr, _653);
                break;
            }
            _667 = texture2.sample(texture2Smplr, _653);
            break;
        } while(false);
        float2 _673 = _633 + float2(0.0, 2.0 * _618.y);
        float4 _687;
        do
        {
            if (_587)
            {
                _687 = texture0.sample(texture0Smplr, _673);
                break;
            }
            if (PixelUniforms.waterFlags.x == 1)
            {
                _687 = texture1.sample(texture1Smplr, _673);
                break;
            }
            _687 = texture2.sample(texture2Smplr, _673);
            break;
        } while(false);
        _698 = PixelUniforms.waterMotion.xy + (float2(dot(_667.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)) - _649, dot(_687.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)) - _649) * PixelUniforms.waterWave.y);
    }
    else
    {
        _698 = float2(0.0);
    }
    int _701 = int(PixelUniforms.waterFrame.y);
    bool _704 = PixelUniforms.waterFrame.z != 0.0;
    float4 _729;
    if (_704)
    {
        _729 = texture4.sample(texture4Smplr, (((_143[_701].xy / float2((_143[_701].w != 0.0) ? _143[_701].w : 1.0)) + select(float2(0.0), _698, bool2(_701 == PixelUniforms.waterFlags.x))) + (PixelUniforms.waterDrift.xy * (1.0 - PixelUniforms.waterFrame.x))));
    }
    else
    {
        _729 = float4(0.0);
    }
    bool _735 = 0 == PixelUniforms.waterFlags.x;
    bool _741;
    if (_704)
    {
        _741 = _701 == 0;
    }
    else
    {
        _741 = false;
    }
    float2 _752;
    if (_741)
    {
        _752 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
    }
    else
    {
        _752 = float2(0.0);
    }
    int _764;
    float4 _838;
    do
    {
        float2 _762 = (_143[0].xy / float2((_143[0].w != 0.0) ? _143[0].w : 1.0)) + (select(float2(0.0), _698, bool2(_735)) + _752);
        _764 = PixelUniforms.coverage.y;
        if ((_764 & 1) != 0)
        {
            uint2 _771 = uint2(texture0.get_width(), texture0.get_height());
            float2 _776 = float2(float(_771.x), float(_771.y));
            float2 _778 = (_762 * _776) - float2(0.5);
            float2 _779 = fract(_778);
            float2 _780 = _778 - _779;
            float2 _781 = _779 * _779;
            float2 _782 = _781 * _779;
            float2 _783 = _779 * 3.0;
            float2 _785 = _781 * 3.0;
            float2 _791 = _782 * 3.0;
            float2 _793 = ((float2(4.0) - (_781 * 6.0)) + _791) * float2(0.16666667163372039794921875);
            float2 _798 = _782 * float2(0.16666667163372039794921875);
            float2 _799 = ((((float2(1.0) - _783) + _785) - _782) * float2(0.16666667163372039794921875)) + _793;
            float2 _800 = ((((float2(1.0) + _783) + _785) - _791) * float2(0.16666667163372039794921875)) + _798;
            float2 _804 = ((_780 - float2(0.5)) + (_793 / _799)) / _776;
            float2 _808 = ((_780 + float2(1.5)) + (_798 / _800)) / _776;
            float _813 = _799.x;
            float _819 = _800.x;
            _838 = (((texture0.sample(texture0Smplr, _804) * _813) + (texture0.sample(texture0Smplr, float2(_808.x, _804.y)) * _819)) * _799.y) + (((texture0.sample(texture0Smplr, float2(_804.x, _808.y)) * _813) + (texture0.sample(texture0Smplr, _808) * _819)) * _800.y);
            break;
        }
        _838 = texture0.sample(texture0Smplr, _762);
        break;
    } while(false);
    bool _842;
    if (_704)
    {
        _842 = 0 == _701;
    }
    else
    {
        _842 = false;
    }
    float4 _849;
    if (_842)
    {
        _849 = mix(_838, _729, float4(PixelUniforms.waterFrame.x));
    }
    else
    {
        _849 = _838;
    }
    int _851 = PixelUniforms.colorStage[0].y & 15;
    bool _858;
    if (_851 != 2)
    {
        _858 = (PixelUniforms.colorStage[0].z & 15) == 2;
    }
    else
    {
        _858 = true;
    }
    bool _876;
    if (!_858)
    {
        bool _875;
        if (PixelUniforms.alphaStage[0].x != 1)
        {
            bool _874;
            if ((PixelUniforms.alphaStage[0].y & 15) != 2)
            {
                _874 = (PixelUniforms.alphaStage[0].z & 15) == 2;
            }
            else
            {
                _874 = true;
            }
            _875 = _874;
        }
        else
        {
            _875 = false;
        }
        _876 = _875;
    }
    else
    {
        _876 = true;
    }
    bool _885;
    if (PixelUniforms.colorStage[0].x != 1)
    {
        _885 = !((PixelUniforms.colorStage[0].w == 0) ? _876 : false);
    }
    else
    {
        _885 = false;
    }
    bool _893;
    if (_885)
    {
        bool _892;
        if (PixelUniforms.colorStage[0].x != 22)
        {
            _892 = PixelUniforms.colorStage[0].x == 23;
        }
        else
        {
            _892 = true;
        }
        _893 = _892;
    }
    else
    {
        _893 = false;
    }
    bool _897;
    if (_885)
    {
        _897 = !_893;
    }
    else
    {
        _897 = false;
    }
    float4 _1178;
    if (_897)
    {
        float4 _909;
        switch (_851)
        {
            case 0:
            {
                _909 = _571;
                break;
            }
            case 1:
            {
                _909 = _571;
                break;
            }
            case 2:
            {
                _909 = _849;
                break;
            }
            case 3:
            {
                _909 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _909 = _576;
                break;
            }
            default:
            {
                _909 = float4(0.0);
                break;
            }
        }
        float4 _915;
        if ((PixelUniforms.colorStage[0].y & 32) != 0)
        {
            _915 = _909.wwww;
        }
        else
        {
            _915 = _909;
        }
        float4 _921;
        if ((PixelUniforms.colorStage[0].y & 16) != 0)
        {
            _921 = float4(1.0) - _915;
        }
        else
        {
            _921 = _915;
        }
        float4 _933;
        switch (PixelUniforms.colorStage[0].z & 15)
        {
            case 0:
            {
                _933 = _571;
                break;
            }
            case 1:
            {
                _933 = _571;
                break;
            }
            case 2:
            {
                _933 = _849;
                break;
            }
            case 3:
            {
                _933 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _933 = _576;
                break;
            }
            default:
            {
                _933 = float4(0.0);
                break;
            }
        }
        float4 _939;
        if ((PixelUniforms.colorStage[0].z & 32) != 0)
        {
            _939 = _933.wwww;
        }
        else
        {
            _939 = _933;
        }
        float4 _945;
        if ((PixelUniforms.colorStage[0].z & 16) != 0)
        {
            _945 = float4(1.0) - _939;
        }
        else
        {
            _945 = _939;
        }
        float4 _1048;
        switch (PixelUniforms.colorStage[0].x)
        {
            case 2:
            {
                _1048 = _921;
                break;
            }
            case 3:
            {
                _1048 = _945;
                break;
            }
            case 4:
            {
                _1048 = _921 * _945;
                break;
            }
            case 5:
            {
                _1048 = (_921 * _945) * 2.0;
                break;
            }
            case 6:
            {
                _1048 = (_921 * _945) * 4.0;
                break;
            }
            case 7:
            {
                _1048 = _921 + _945;
                break;
            }
            case 8:
            {
                _1048 = (_921 + _945) - float4(0.5);
                break;
            }
            case 9:
            {
                _1048 = ((_921 + _945) - float4(0.5)) * 2.0;
                break;
            }
            case 10:
            {
                _1048 = _921 - _945;
                break;
            }
            case 11:
            {
                _1048 = (_921 + _945) - (_921 * _945);
                break;
            }
            case 12:
            {
                _1048 = mix(_945, _921, float4(_571.w));
                break;
            }
            case 13:
            {
                _1048 = mix(_945, _921, float4(_849.w));
                break;
            }
            case 14:
            {
                _1048 = mix(_945, _921, float4(PixelUniforms.textureFactor.w));
                break;
            }
            case 15:
            {
                _1048 = _921 + (_945 * (1.0 - _849.w));
                break;
            }
            case 16:
            {
                _1048 = mix(_945, _921, float4(_571.w));
                break;
            }
            case 18:
            {
                _1048 = float4(_921.xyz + (_945.xyz * _921.w), _138);
                break;
            }
            case 19:
            {
                _1048 = float4((_921.xyz * _945.xyz) + float3(_921.w), _138);
                break;
            }
            case 20:
            {
                _1048 = float4((_945.xyz * (1.0 - _921.w)) + _921.xyz, _138);
                break;
            }
            case 21:
            {
                _1048 = float4(((float3(1.0) - _921.xyz) * _945.xyz) + float3(_921.w), _138);
                break;
            }
            case 24:
            {
                _1048 = float4(fast::clamp(dot(_921.xyz - float3(0.5), _945.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                break;
            }
            default:
            {
                _1048 = _571;
                break;
            }
        }
        float _1172;
        if (PixelUniforms.alphaStage[0].x != 1)
        {
            float4 _1065;
            switch (PixelUniforms.alphaStage[0].y & 15)
            {
                case 0:
                {
                    _1065 = _571;
                    break;
                }
                case 1:
                {
                    _1065 = _571;
                    break;
                }
                case 2:
                {
                    _1065 = _849;
                    break;
                }
                case 3:
                {
                    _1065 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1065 = _576;
                    break;
                }
                default:
                {
                    _1065 = float4(0.0);
                    break;
                }
            }
            float4 _1071;
            if ((PixelUniforms.alphaStage[0].y & 32) != 0)
            {
                _1071 = _1065.wwww;
            }
            else
            {
                _1071 = _1065;
            }
            float4 _1077;
            if ((PixelUniforms.alphaStage[0].y & 16) != 0)
            {
                _1077 = float4(1.0) - _1071;
            }
            else
            {
                _1077 = _1071;
            }
            float4 _1089;
            switch (PixelUniforms.alphaStage[0].z & 15)
            {
                case 0:
                {
                    _1089 = _571;
                    break;
                }
                case 1:
                {
                    _1089 = _571;
                    break;
                }
                case 2:
                {
                    _1089 = _849;
                    break;
                }
                case 3:
                {
                    _1089 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1089 = _576;
                    break;
                }
                default:
                {
                    _1089 = float4(0.0);
                    break;
                }
            }
            float4 _1095;
            if ((PixelUniforms.alphaStage[0].z & 32) != 0)
            {
                _1095 = _1089.wwww;
            }
            else
            {
                _1095 = _1089;
            }
            float4 _1101;
            if ((PixelUniforms.alphaStage[0].z & 16) != 0)
            {
                _1101 = float4(1.0) - _1095;
            }
            else
            {
                _1101 = _1095;
            }
            float4 _1170;
            switch (PixelUniforms.alphaStage[0].x)
            {
                case 2:
                {
                    _1170 = _1077;
                    break;
                }
                case 3:
                {
                    _1170 = _1101;
                    break;
                }
                case 4:
                {
                    _1170 = _1077 * _1101;
                    break;
                }
                case 5:
                {
                    _1170 = (_1077 * _1101) * 2.0;
                    break;
                }
                case 6:
                {
                    _1170 = (_1077 * _1101) * 4.0;
                    break;
                }
                case 7:
                {
                    _1170 = _1077 + _1101;
                    break;
                }
                case 8:
                {
                    _1170 = (_1077 + _1101) - float4(0.5);
                    break;
                }
                case 9:
                {
                    _1170 = ((_1077 + _1101) - float4(0.5)) * 2.0;
                    break;
                }
                case 10:
                {
                    _1170 = _1077 - _1101;
                    break;
                }
                case 11:
                {
                    _1170 = (_1077 + _1101) - (_1077 * _1101);
                    break;
                }
                case 12:
                {
                    _1170 = mix(_1101, _1077, float4(_571.w));
                    break;
                }
                case 13:
                {
                    _1170 = mix(_1101, _1077, float4(_849.w));
                    break;
                }
                case 14:
                {
                    _1170 = mix(_1101, _1077, float4(PixelUniforms.textureFactor.w));
                    break;
                }
                case 15:
                {
                    _1170 = _1077 + (_1101 * (1.0 - _849.w));
                    break;
                }
                case 16:
                {
                    _1170 = mix(_1101, _1077, float4(_571.w));
                    break;
                }
                case 18:
                {
                    _1170 = float4(_140, _140, _140, _1077.w);
                    break;
                }
                case 19:
                {
                    _1170 = float4(_140, _140, _140, _1077.w);
                    break;
                }
                case 20:
                {
                    _1170 = float4(_140, _140, _140, _1077.w);
                    break;
                }
                case 21:
                {
                    _1170 = float4(_140, _140, _140, _1077.w);
                    break;
                }
                case 24:
                {
                    _1170 = float4(fast::clamp(dot(_1077.xyz - float3(0.5), _1101.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                    break;
                }
                default:
                {
                    _1170 = _571;
                    break;
                }
            }
            _1172 = _1170.w;
        }
        else
        {
            _1172 = _571.w;
        }
        _1178 = fast::clamp(float4(_1048.xyz, _1172), float4(0.0), float4(1.0));
    }
    else
    {
        _1178 = _571;
    }
    float2 _1197;
    if (_893)
    {
        _1197 = float2((PixelUniforms.bumpMatrix[0].x * _849.x) + (PixelUniforms.bumpMatrix[0].z * _849.y), (PixelUniforms.bumpMatrix[0].y * _849.x) + (PixelUniforms.bumpMatrix[0].w * _849.y));
    }
    else
    {
        _1197 = float2(0.0);
    }
    bool _1203 = 1 == PixelUniforms.waterFlags.x;
    bool _1210;
    if (_704)
    {
        _1210 = _701 == 1;
    }
    else
    {
        _1210 = false;
    }
    float2 _1221;
    if (_1210)
    {
        _1221 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
    }
    else
    {
        _1221 = float2(0.0);
    }
    float4 _1305;
    do
    {
        float2 _1231 = (_143[1].xy / float2((_143[1].w != 0.0) ? _143[1].w : 1.0)) + ((_1197 + select(float2(0.0), _698, bool2(_1203))) + _1221);
        if ((_764 & 2) != 0)
        {
            uint2 _1238 = uint2(texture1.get_width(), texture1.get_height());
            float2 _1243 = float2(float(_1238.x), float(_1238.y));
            float2 _1245 = (_1231 * _1243) - float2(0.5);
            float2 _1246 = fract(_1245);
            float2 _1247 = _1245 - _1246;
            float2 _1248 = _1246 * _1246;
            float2 _1249 = _1248 * _1246;
            float2 _1250 = _1246 * 3.0;
            float2 _1252 = _1248 * 3.0;
            float2 _1258 = _1249 * 3.0;
            float2 _1260 = ((float2(4.0) - (_1248 * 6.0)) + _1258) * float2(0.16666667163372039794921875);
            float2 _1265 = _1249 * float2(0.16666667163372039794921875);
            float2 _1266 = ((((float2(1.0) - _1250) + _1252) - _1249) * float2(0.16666667163372039794921875)) + _1260;
            float2 _1267 = ((((float2(1.0) + _1250) + _1252) - _1258) * float2(0.16666667163372039794921875)) + _1265;
            float2 _1271 = ((_1247 - float2(0.5)) + (_1260 / _1266)) / _1243;
            float2 _1275 = ((_1247 + float2(1.5)) + (_1265 / _1267)) / _1243;
            float _1280 = _1266.x;
            float _1286 = _1267.x;
            _1305 = (((texture1.sample(texture1Smplr, _1271) * _1280) + (texture1.sample(texture1Smplr, float2(_1275.x, _1271.y)) * _1286)) * _1266.y) + (((texture1.sample(texture1Smplr, float2(_1271.x, _1275.y)) * _1280) + (texture1.sample(texture1Smplr, _1275) * _1286)) * _1267.y);
            break;
        }
        _1305 = texture1.sample(texture1Smplr, _1231);
        break;
    } while(false);
    bool _1309;
    if (_704)
    {
        _1309 = 1 == _701;
    }
    else
    {
        _1309 = false;
    }
    float4 _1316;
    if (_1309)
    {
        _1316 = mix(_1305, _729, float4(PixelUniforms.waterFrame.x));
    }
    else
    {
        _1316 = _1305;
    }
    int _1318 = PixelUniforms.colorStage[1].y & 15;
    bool _1325;
    if (_1318 != 2)
    {
        _1325 = (PixelUniforms.colorStage[1].z & 15) == 2;
    }
    else
    {
        _1325 = true;
    }
    bool _1343;
    if (!_1325)
    {
        bool _1342;
        if (PixelUniforms.alphaStage[1].x != 1)
        {
            bool _1341;
            if ((PixelUniforms.alphaStage[1].y & 15) != 2)
            {
                _1341 = (PixelUniforms.alphaStage[1].z & 15) == 2;
            }
            else
            {
                _1341 = true;
            }
            _1342 = _1341;
        }
        else
        {
            _1342 = false;
        }
        _1343 = _1342;
    }
    else
    {
        _1343 = true;
    }
    bool _1348;
    if (_885)
    {
        _1348 = PixelUniforms.colorStage[1].x != 1;
    }
    else
    {
        _1348 = false;
    }
    bool _1355;
    if (_1348)
    {
        _1355 = !((PixelUniforms.colorStage[1].w == 0) ? _1343 : false);
    }
    else
    {
        _1355 = false;
    }
    bool _1364;
    if (_1355)
    {
        bool _1363;
        if (PixelUniforms.colorStage[1].x != 22)
        {
            _1363 = PixelUniforms.colorStage[1].x == 23;
        }
        else
        {
            _1363 = true;
        }
        _1364 = _1363;
    }
    else
    {
        _1364 = false;
    }
    bool _1368;
    if (_1355)
    {
        _1368 = !_1364;
    }
    else
    {
        _1368 = false;
    }
    float4 _1651;
    if (_1368)
    {
        float4 _1381;
        switch (_1318)
        {
            case 0:
            {
                _1381 = _571;
                break;
            }
            case 1:
            {
                _1381 = _1178;
                break;
            }
            case 2:
            {
                _1381 = _1316;
                break;
            }
            case 3:
            {
                _1381 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1381 = _576;
                break;
            }
            default:
            {
                _1381 = float4(0.0);
                break;
            }
        }
        float4 _1387;
        if ((PixelUniforms.colorStage[1].y & 32) != 0)
        {
            _1387 = _1381.wwww;
        }
        else
        {
            _1387 = _1381;
        }
        float4 _1393;
        if ((PixelUniforms.colorStage[1].y & 16) != 0)
        {
            _1393 = float4(1.0) - _1387;
        }
        else
        {
            _1393 = _1387;
        }
        float4 _1405;
        switch (PixelUniforms.colorStage[1].z & 15)
        {
            case 0:
            {
                _1405 = _571;
                break;
            }
            case 1:
            {
                _1405 = _1178;
                break;
            }
            case 2:
            {
                _1405 = _1316;
                break;
            }
            case 3:
            {
                _1405 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1405 = _576;
                break;
            }
            default:
            {
                _1405 = float4(0.0);
                break;
            }
        }
        float4 _1411;
        if ((PixelUniforms.colorStage[1].z & 32) != 0)
        {
            _1411 = _1405.wwww;
        }
        else
        {
            _1411 = _1405;
        }
        float4 _1417;
        if ((PixelUniforms.colorStage[1].z & 16) != 0)
        {
            _1417 = float4(1.0) - _1411;
        }
        else
        {
            _1417 = _1411;
        }
        float4 _1520;
        switch (PixelUniforms.colorStage[1].x)
        {
            case 2:
            {
                _1520 = _1393;
                break;
            }
            case 3:
            {
                _1520 = _1417;
                break;
            }
            case 4:
            {
                _1520 = _1393 * _1417;
                break;
            }
            case 5:
            {
                _1520 = (_1393 * _1417) * 2.0;
                break;
            }
            case 6:
            {
                _1520 = (_1393 * _1417) * 4.0;
                break;
            }
            case 7:
            {
                _1520 = _1393 + _1417;
                break;
            }
            case 8:
            {
                _1520 = (_1393 + _1417) - float4(0.5);
                break;
            }
            case 9:
            {
                _1520 = ((_1393 + _1417) - float4(0.5)) * 2.0;
                break;
            }
            case 10:
            {
                _1520 = _1393 - _1417;
                break;
            }
            case 11:
            {
                _1520 = (_1393 + _1417) - (_1393 * _1417);
                break;
            }
            case 12:
            {
                _1520 = mix(_1417, _1393, float4(_571.w));
                break;
            }
            case 13:
            {
                _1520 = mix(_1417, _1393, float4(_1316.w));
                break;
            }
            case 14:
            {
                _1520 = mix(_1417, _1393, float4(PixelUniforms.textureFactor.w));
                break;
            }
            case 15:
            {
                _1520 = _1393 + (_1417 * (1.0 - _1316.w));
                break;
            }
            case 16:
            {
                _1520 = mix(_1417, _1393, float4(_1178.w));
                break;
            }
            case 18:
            {
                _1520 = float4(_1393.xyz + (_1417.xyz * _1393.w), _138);
                break;
            }
            case 19:
            {
                _1520 = float4((_1393.xyz * _1417.xyz) + float3(_1393.w), _138);
                break;
            }
            case 20:
            {
                _1520 = float4((_1417.xyz * (1.0 - _1393.w)) + _1393.xyz, _138);
                break;
            }
            case 21:
            {
                _1520 = float4(((float3(1.0) - _1393.xyz) * _1417.xyz) + float3(_1393.w), _138);
                break;
            }
            case 24:
            {
                _1520 = float4(fast::clamp(dot(_1393.xyz - float3(0.5), _1417.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                break;
            }
            default:
            {
                _1520 = _1178;
                break;
            }
        }
        float _1645;
        if (PixelUniforms.alphaStage[1].x != 1)
        {
            float4 _1537;
            switch (PixelUniforms.alphaStage[1].y & 15)
            {
                case 0:
                {
                    _1537 = _571;
                    break;
                }
                case 1:
                {
                    _1537 = _1178;
                    break;
                }
                case 2:
                {
                    _1537 = _1316;
                    break;
                }
                case 3:
                {
                    _1537 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1537 = _576;
                    break;
                }
                default:
                {
                    _1537 = float4(0.0);
                    break;
                }
            }
            float4 _1543;
            if ((PixelUniforms.alphaStage[1].y & 32) != 0)
            {
                _1543 = _1537.wwww;
            }
            else
            {
                _1543 = _1537;
            }
            float4 _1549;
            if ((PixelUniforms.alphaStage[1].y & 16) != 0)
            {
                _1549 = float4(1.0) - _1543;
            }
            else
            {
                _1549 = _1543;
            }
            float4 _1561;
            switch (PixelUniforms.alphaStage[1].z & 15)
            {
                case 0:
                {
                    _1561 = _571;
                    break;
                }
                case 1:
                {
                    _1561 = _1178;
                    break;
                }
                case 2:
                {
                    _1561 = _1316;
                    break;
                }
                case 3:
                {
                    _1561 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1561 = _576;
                    break;
                }
                default:
                {
                    _1561 = float4(0.0);
                    break;
                }
            }
            float4 _1567;
            if ((PixelUniforms.alphaStage[1].z & 32) != 0)
            {
                _1567 = _1561.wwww;
            }
            else
            {
                _1567 = _1561;
            }
            float4 _1573;
            if ((PixelUniforms.alphaStage[1].z & 16) != 0)
            {
                _1573 = float4(1.0) - _1567;
            }
            else
            {
                _1573 = _1567;
            }
            float4 _1643;
            switch (PixelUniforms.alphaStage[1].x)
            {
                case 2:
                {
                    _1643 = _1549;
                    break;
                }
                case 3:
                {
                    _1643 = _1573;
                    break;
                }
                case 4:
                {
                    _1643 = _1549 * _1573;
                    break;
                }
                case 5:
                {
                    _1643 = (_1549 * _1573) * 2.0;
                    break;
                }
                case 6:
                {
                    _1643 = (_1549 * _1573) * 4.0;
                    break;
                }
                case 7:
                {
                    _1643 = _1549 + _1573;
                    break;
                }
                case 8:
                {
                    _1643 = (_1549 + _1573) - float4(0.5);
                    break;
                }
                case 9:
                {
                    _1643 = ((_1549 + _1573) - float4(0.5)) * 2.0;
                    break;
                }
                case 10:
                {
                    _1643 = _1549 - _1573;
                    break;
                }
                case 11:
                {
                    _1643 = (_1549 + _1573) - (_1549 * _1573);
                    break;
                }
                case 12:
                {
                    _1643 = mix(_1573, _1549, float4(_571.w));
                    break;
                }
                case 13:
                {
                    _1643 = mix(_1573, _1549, float4(_1316.w));
                    break;
                }
                case 14:
                {
                    _1643 = mix(_1573, _1549, float4(PixelUniforms.textureFactor.w));
                    break;
                }
                case 15:
                {
                    _1643 = _1549 + (_1573 * (1.0 - _1316.w));
                    break;
                }
                case 16:
                {
                    _1643 = mix(_1573, _1549, float4(_1178.w));
                    break;
                }
                case 18:
                {
                    _1643 = float4(_140, _140, _140, _1549.w);
                    break;
                }
                case 19:
                {
                    _1643 = float4(_140, _140, _140, _1549.w);
                    break;
                }
                case 20:
                {
                    _1643 = float4(_140, _140, _140, _1549.w);
                    break;
                }
                case 21:
                {
                    _1643 = float4(_140, _140, _140, _1549.w);
                    break;
                }
                case 24:
                {
                    _1643 = float4(fast::clamp(dot(_1549.xyz - float3(0.5), _1573.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                    break;
                }
                default:
                {
                    _1643 = _1178;
                    break;
                }
            }
            _1645 = _1643.w;
        }
        else
        {
            _1645 = _1178.w;
        }
        _1651 = fast::clamp(float4(_1520.xyz, _1645), float4(0.0), float4(1.0));
    }
    else
    {
        _1651 = _1178;
    }
    float2 _1670;
    if (_1364)
    {
        _1670 = float2((PixelUniforms.bumpMatrix[1].x * _1316.x) + (PixelUniforms.bumpMatrix[1].z * _1316.y), (PixelUniforms.bumpMatrix[1].y * _1316.x) + (PixelUniforms.bumpMatrix[1].w * _1316.y));
    }
    else
    {
        _1670 = float2(0.0);
    }
    bool _1683;
    if (_704)
    {
        _1683 = _701 == 2;
    }
    else
    {
        _1683 = false;
    }
    float2 _1694;
    if (_1683)
    {
        _1694 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
    }
    else
    {
        _1694 = float2(0.0);
    }
    float4 _1778;
    do
    {
        float2 _1704 = (_143[2].xy / float2((_143[2].w != 0.0) ? _143[2].w : 1.0)) + ((_1670 + select(float2(0.0), _698, bool2(2 == PixelUniforms.waterFlags.x))) + _1694);
        if ((_764 & 4) != 0)
        {
            uint2 _1711 = uint2(texture2.get_width(), texture2.get_height());
            float2 _1716 = float2(float(_1711.x), float(_1711.y));
            float2 _1718 = (_1704 * _1716) - float2(0.5);
            float2 _1719 = fract(_1718);
            float2 _1720 = _1718 - _1719;
            float2 _1721 = _1719 * _1719;
            float2 _1722 = _1721 * _1719;
            float2 _1723 = _1719 * 3.0;
            float2 _1725 = _1721 * 3.0;
            float2 _1731 = _1722 * 3.0;
            float2 _1733 = ((float2(4.0) - (_1721 * 6.0)) + _1731) * float2(0.16666667163372039794921875);
            float2 _1738 = _1722 * float2(0.16666667163372039794921875);
            float2 _1739 = ((((float2(1.0) - _1723) + _1725) - _1722) * float2(0.16666667163372039794921875)) + _1733;
            float2 _1740 = ((((float2(1.0) + _1723) + _1725) - _1731) * float2(0.16666667163372039794921875)) + _1738;
            float2 _1744 = ((_1720 - float2(0.5)) + (_1733 / _1739)) / _1716;
            float2 _1748 = ((_1720 + float2(1.5)) + (_1738 / _1740)) / _1716;
            float _1753 = _1739.x;
            float _1759 = _1740.x;
            _1778 = (((texture2.sample(texture2Smplr, _1744) * _1753) + (texture2.sample(texture2Smplr, float2(_1748.x, _1744.y)) * _1759)) * _1739.y) + (((texture2.sample(texture2Smplr, float2(_1744.x, _1748.y)) * _1753) + (texture2.sample(texture2Smplr, _1748) * _1759)) * _1740.y);
            break;
        }
        _1778 = texture2.sample(texture2Smplr, _1704);
        break;
    } while(false);
    bool _1782;
    if (_704)
    {
        _1782 = 2 == _701;
    }
    else
    {
        _1782 = false;
    }
    float4 _1789;
    if (_1782)
    {
        _1789 = mix(_1778, _729, float4(PixelUniforms.waterFrame.x));
    }
    else
    {
        _1789 = _1778;
    }
    int _1791 = PixelUniforms.colorStage[2].y & 15;
    bool _1798;
    if (_1791 != 2)
    {
        _1798 = (PixelUniforms.colorStage[2].z & 15) == 2;
    }
    else
    {
        _1798 = true;
    }
    bool _1816;
    if (!_1798)
    {
        bool _1815;
        if (PixelUniforms.alphaStage[2].x != 1)
        {
            bool _1814;
            if ((PixelUniforms.alphaStage[2].y & 15) != 2)
            {
                _1814 = (PixelUniforms.alphaStage[2].z & 15) == 2;
            }
            else
            {
                _1814 = true;
            }
            _1815 = _1814;
        }
        else
        {
            _1815 = false;
        }
        _1816 = _1815;
    }
    else
    {
        _1816 = true;
    }
    bool _1821;
    if (_1355)
    {
        _1821 = PixelUniforms.colorStage[2].x != 1;
    }
    else
    {
        _1821 = false;
    }
    bool _1828;
    if (_1821)
    {
        _1828 = !((PixelUniforms.colorStage[2].w == 0) ? _1816 : false);
    }
    else
    {
        _1828 = false;
    }
    bool _1837;
    if (_1828)
    {
        bool _1836;
        if (PixelUniforms.colorStage[2].x != 22)
        {
            _1836 = PixelUniforms.colorStage[2].x == 23;
        }
        else
        {
            _1836 = true;
        }
        _1837 = _1836;
    }
    else
    {
        _1837 = false;
    }
    bool _1841;
    if (_1828)
    {
        _1841 = !_1837;
    }
    else
    {
        _1841 = false;
    }
    float4 _2124;
    if (_1841)
    {
        float4 _1854;
        switch (_1791)
        {
            case 0:
            {
                _1854 = _571;
                break;
            }
            case 1:
            {
                _1854 = _1651;
                break;
            }
            case 2:
            {
                _1854 = _1789;
                break;
            }
            case 3:
            {
                _1854 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1854 = _576;
                break;
            }
            default:
            {
                _1854 = float4(0.0);
                break;
            }
        }
        float4 _1860;
        if ((PixelUniforms.colorStage[2].y & 32) != 0)
        {
            _1860 = _1854.wwww;
        }
        else
        {
            _1860 = _1854;
        }
        float4 _1866;
        if ((PixelUniforms.colorStage[2].y & 16) != 0)
        {
            _1866 = float4(1.0) - _1860;
        }
        else
        {
            _1866 = _1860;
        }
        float4 _1878;
        switch (PixelUniforms.colorStage[2].z & 15)
        {
            case 0:
            {
                _1878 = _571;
                break;
            }
            case 1:
            {
                _1878 = _1651;
                break;
            }
            case 2:
            {
                _1878 = _1789;
                break;
            }
            case 3:
            {
                _1878 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1878 = _576;
                break;
            }
            default:
            {
                _1878 = float4(0.0);
                break;
            }
        }
        float4 _1884;
        if ((PixelUniforms.colorStage[2].z & 32) != 0)
        {
            _1884 = _1878.wwww;
        }
        else
        {
            _1884 = _1878;
        }
        float4 _1890;
        if ((PixelUniforms.colorStage[2].z & 16) != 0)
        {
            _1890 = float4(1.0) - _1884;
        }
        else
        {
            _1890 = _1884;
        }
        float4 _1993;
        switch (PixelUniforms.colorStage[2].x)
        {
            case 2:
            {
                _1993 = _1866;
                break;
            }
            case 3:
            {
                _1993 = _1890;
                break;
            }
            case 4:
            {
                _1993 = _1866 * _1890;
                break;
            }
            case 5:
            {
                _1993 = (_1866 * _1890) * 2.0;
                break;
            }
            case 6:
            {
                _1993 = (_1866 * _1890) * 4.0;
                break;
            }
            case 7:
            {
                _1993 = _1866 + _1890;
                break;
            }
            case 8:
            {
                _1993 = (_1866 + _1890) - float4(0.5);
                break;
            }
            case 9:
            {
                _1993 = ((_1866 + _1890) - float4(0.5)) * 2.0;
                break;
            }
            case 10:
            {
                _1993 = _1866 - _1890;
                break;
            }
            case 11:
            {
                _1993 = (_1866 + _1890) - (_1866 * _1890);
                break;
            }
            case 12:
            {
                _1993 = mix(_1890, _1866, float4(_571.w));
                break;
            }
            case 13:
            {
                _1993 = mix(_1890, _1866, float4(_1789.w));
                break;
            }
            case 14:
            {
                _1993 = mix(_1890, _1866, float4(PixelUniforms.textureFactor.w));
                break;
            }
            case 15:
            {
                _1993 = _1866 + (_1890 * (1.0 - _1789.w));
                break;
            }
            case 16:
            {
                _1993 = mix(_1890, _1866, float4(_1651.w));
                break;
            }
            case 18:
            {
                _1993 = float4(_1866.xyz + (_1890.xyz * _1866.w), _138);
                break;
            }
            case 19:
            {
                _1993 = float4((_1866.xyz * _1890.xyz) + float3(_1866.w), _138);
                break;
            }
            case 20:
            {
                _1993 = float4((_1890.xyz * (1.0 - _1866.w)) + _1866.xyz, _138);
                break;
            }
            case 21:
            {
                _1993 = float4(((float3(1.0) - _1866.xyz) * _1890.xyz) + float3(_1866.w), _138);
                break;
            }
            case 24:
            {
                _1993 = float4(fast::clamp(dot(_1866.xyz - float3(0.5), _1890.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                break;
            }
            default:
            {
                _1993 = _1651;
                break;
            }
        }
        float _2118;
        if (PixelUniforms.alphaStage[2].x != 1)
        {
            float4 _2010;
            switch (PixelUniforms.alphaStage[2].y & 15)
            {
                case 0:
                {
                    _2010 = _571;
                    break;
                }
                case 1:
                {
                    _2010 = _1651;
                    break;
                }
                case 2:
                {
                    _2010 = _1789;
                    break;
                }
                case 3:
                {
                    _2010 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _2010 = _576;
                    break;
                }
                default:
                {
                    _2010 = float4(0.0);
                    break;
                }
            }
            float4 _2016;
            if ((PixelUniforms.alphaStage[2].y & 32) != 0)
            {
                _2016 = _2010.wwww;
            }
            else
            {
                _2016 = _2010;
            }
            float4 _2022;
            if ((PixelUniforms.alphaStage[2].y & 16) != 0)
            {
                _2022 = float4(1.0) - _2016;
            }
            else
            {
                _2022 = _2016;
            }
            float4 _2034;
            switch (PixelUniforms.alphaStage[2].z & 15)
            {
                case 0:
                {
                    _2034 = _571;
                    break;
                }
                case 1:
                {
                    _2034 = _1651;
                    break;
                }
                case 2:
                {
                    _2034 = _1789;
                    break;
                }
                case 3:
                {
                    _2034 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _2034 = _576;
                    break;
                }
                default:
                {
                    _2034 = float4(0.0);
                    break;
                }
            }
            float4 _2040;
            if ((PixelUniforms.alphaStage[2].z & 32) != 0)
            {
                _2040 = _2034.wwww;
            }
            else
            {
                _2040 = _2034;
            }
            float4 _2046;
            if ((PixelUniforms.alphaStage[2].z & 16) != 0)
            {
                _2046 = float4(1.0) - _2040;
            }
            else
            {
                _2046 = _2040;
            }
            float4 _2116;
            switch (PixelUniforms.alphaStage[2].x)
            {
                case 2:
                {
                    _2116 = _2022;
                    break;
                }
                case 3:
                {
                    _2116 = _2046;
                    break;
                }
                case 4:
                {
                    _2116 = _2022 * _2046;
                    break;
                }
                case 5:
                {
                    _2116 = (_2022 * _2046) * 2.0;
                    break;
                }
                case 6:
                {
                    _2116 = (_2022 * _2046) * 4.0;
                    break;
                }
                case 7:
                {
                    _2116 = _2022 + _2046;
                    break;
                }
                case 8:
                {
                    _2116 = (_2022 + _2046) - float4(0.5);
                    break;
                }
                case 9:
                {
                    _2116 = ((_2022 + _2046) - float4(0.5)) * 2.0;
                    break;
                }
                case 10:
                {
                    _2116 = _2022 - _2046;
                    break;
                }
                case 11:
                {
                    _2116 = (_2022 + _2046) - (_2022 * _2046);
                    break;
                }
                case 12:
                {
                    _2116 = mix(_2046, _2022, float4(_571.w));
                    break;
                }
                case 13:
                {
                    _2116 = mix(_2046, _2022, float4(_1789.w));
                    break;
                }
                case 14:
                {
                    _2116 = mix(_2046, _2022, float4(PixelUniforms.textureFactor.w));
                    break;
                }
                case 15:
                {
                    _2116 = _2022 + (_2046 * (1.0 - _1789.w));
                    break;
                }
                case 16:
                {
                    _2116 = mix(_2046, _2022, float4(_1651.w));
                    break;
                }
                case 18:
                {
                    _2116 = float4(_140, _140, _140, _2022.w);
                    break;
                }
                case 19:
                {
                    _2116 = float4(_140, _140, _140, _2022.w);
                    break;
                }
                case 20:
                {
                    _2116 = float4(_140, _140, _140, _2022.w);
                    break;
                }
                case 21:
                {
                    _2116 = float4(_140, _140, _140, _2022.w);
                    break;
                }
                case 24:
                {
                    _2116 = float4(fast::clamp(dot(_2022.xyz - float3(0.5), _2046.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                    break;
                }
                default:
                {
                    _2116 = _1651;
                    break;
                }
            }
            _2118 = _2116.w;
        }
        else
        {
            _2118 = _1651.w;
        }
        _2124 = fast::clamp(float4(_1993.xyz, _2118), float4(0.0), float4(1.0));
    }
    else
    {
        _2124 = _1651;
    }
    float4 _2134;
    if (PixelUniforms.pixelFlags.y != 0)
    {
        float3 _2132 = fast::clamp(_2124.xyz + _572, float3(0.0), float3(1.0));
        _2134 = float4(_2132.x, _2132.y, _2132.z, _2124.w);
    }
    else
    {
        _2134 = _2124;
    }
    float _2136 = fwidth(_2134.w);
    float4 _2188;
    if (PixelUniforms.coverage.x != 0)
    {
        float _2183 = fast::clamp(((_2134.w - (float(PixelUniforms.pixelFlags.w) * 0.0039215688593685626983642578125)) / precise::max(_2136, 9.9999997473787516355514526367188e-05)) + 0.5, 0.0, 1.0);
        float4 _2184 = _2134;
        _2184.w = _2183;
        if (_2183 <= 0.0)
        {
            discard_fragment();
        }
        _2188 = _2184;
    }
    else
    {
        bool _2172;
        if (PixelUniforms.pixelFlags.z != 0)
        {
            int _2154 = int(floor((fast::clamp(_2134.w, 0.0, 1.0) * 255.0) + 0.5));
            bool _2170;
            switch (PixelUniforms.pixelFlags.z)
            {
                case 1:
                {
                    _2170 = false;
                    break;
                }
                case 2:
                {
                    _2170 = _2154 < PixelUniforms.pixelFlags.w;
                    break;
                }
                case 3:
                {
                    _2170 = _2154 == PixelUniforms.pixelFlags.w;
                    break;
                }
                case 4:
                {
                    _2170 = _2154 <= PixelUniforms.pixelFlags.w;
                    break;
                }
                case 5:
                {
                    _2170 = _2154 > PixelUniforms.pixelFlags.w;
                    break;
                }
                case 6:
                {
                    _2170 = _2154 != PixelUniforms.pixelFlags.w;
                    break;
                }
                case 7:
                {
                    _2170 = _2154 >= PixelUniforms.pixelFlags.w;
                    break;
                }
                default:
                {
                    _2170 = true;
                    break;
                }
            }
            _2172 = !_2170;
        }
        else
        {
            _2172 = false;
        }
        if (_2172)
        {
            discard_fragment();
        }
        _2188 = _2134;
    }
    if (PixelUniforms.dither.z != 0.0)
    {
        int _2198 = int(gl_FragCoord.y);
        int _2200 = (int(gl_FragCoord.x) & 7) ^ (_2198 & 7);
        float _2220 = (float(((((((_2200 & 1) << 5) | ((_2198 & 1) << 4)) | ((_2200 & 2) << 2)) | ((_2198 & 2) << 1)) | ((_2200 & 4) >> 1)) | ((_2198 & 4) >> 2)) + 0.5) * 0.015625;
        bool _2229;
        if ((isunordered(_2220, PixelUniforms.dither.x) || _2220 >= PixelUniforms.dither.x))
        {
            _2229 = _2220 >= PixelUniforms.dither.y;
        }
        else
        {
            _2229 = true;
        }
        if (_2229)
        {
            discard_fragment();
        }
    }
    float4 _2505;
    float _2506;
    if (PixelUniforms.shadow.x != 0)
    {
        float _2501;
        do
        {
            float4 _2242 = float4(in.in_var_TEXCOORD5.xyz, 1.0);
            float _2251 = dot(_2242, PixelUniforms.shadowRows[2]);
            float3 _2252 = float3(dot(_2242, PixelUniforms.shadowRows[0]), dot(_2242, PixelUniforms.shadowRows[1]), _2251);
            float3 _2261 = floor((_2252 * ShadowUniforms.sliceScale.xyz) + ShadowUniforms.sliceOffset.xyz);
            float _2262 = _2261.x;
            bool _2268;
            if ((isunordered(_2262, 0.0) || _2262 >= 0.0))
            {
                _2268 = _2261.y < 0.0;
            }
            else
            {
                _2268 = true;
            }
            bool _2274;
            if (!_2268)
            {
                _2274 = _2261.z < 0.0;
            }
            else
            {
                _2274 = true;
            }
            bool _2279;
            if (!_2274)
            {
                _2279 = _2262 > 23.0;
            }
            else
            {
                _2279 = true;
            }
            bool _2285;
            if (!_2279)
            {
                _2285 = _2261.y > 23.0;
            }
            else
            {
                _2285 = true;
            }
            bool _2291;
            if (!_2285)
            {
                _2291 = _2261.z > 23.0;
            }
            else
            {
                _2291 = true;
            }
            if (_2291)
            {
                _2501 = 1.0;
                break;
            }
            int _2294 = int(_2262);
            int _2298 = int(_2261.y);
            int _2302 = int(_2261.z);
            int _2312 = ((PixelUniforms.shadow.y & ShadowUniforms.slicesXY[_2294].x) & ShadowUniforms.slicesXY[_2298].z) & ShadowUniforms.slicesZ[_2302].x;
            int _2320 = ((PixelUniforms.shadow.z & ShadowUniforms.slicesXY[_2294].y) & ShadowUniforms.slicesXY[_2298].w) & ShadowUniforms.slicesZ[_2302].y;
            float3 _2321 = cross(_153, _154);
            float _2322 = dot(_2321, _2321);
            float3 _2330;
            if (_2322 > 0.0)
            {
                _2330 = _2321 * (1.0 / sqrt(_2322));
            }
            else
            {
                _2330 = float3(0.0);
            }
            float3 _2336;
            if (dot(_2330, in.in_var_TEXCOORD5.xyz) > 0.0)
            {
                _2336 = -_2330;
            }
            else
            {
                _2336 = _2330;
            }
            float _2338 = dot(_2336, PixelUniforms.shadowRows[2].xyz);
            float _2347 = ((_2251 - ShadowUniforms.sun.y) * ShadowUniforms.sun.z) - ShadowUniforms.sun.w;
            float _2349;
            _2349 = 1.0;
            float _2350;
            int _2353;
            int _2355;
            int _2352 = _2320;
            int _2354 = _2312;
            for (;;)
            {
                bool _2362;
                if (_2354 == 0)
                {
                    _2362 = _2352 != 0;
                }
                else
                {
                    _2362 = true;
                }
                if (_2362)
                {
                    int _2379;
                    if (_2354 != 0)
                    {
                        _2353 = _2352;
                        _2355 = _2354 & (_2354 - 1);
                        _2379 = int(spvFindLSB(uint(_2354)));
                    }
                    else
                    {
                        _2353 = _2352 & (_2352 - 1);
                        _2355 = _2354;
                        _2379 = 32 + int(spvFindLSB(uint(_2352)));
                    }
                    float2 _2388 = (_2252.xy * ShadowUniforms.casterMap[_2379].xy) + ShadowUniforms.casterMap[_2379].zw;
                    float _2389 = _2388.x;
                    bool _2397;
                    if ((isunordered(_2389, ShadowUniforms.casterTile[_2379].x) || _2389 >= ShadowUniforms.casterTile[_2379].x))
                    {
                        _2397 = _2388.y < ShadowUniforms.casterTile[_2379].y;
                    }
                    else
                    {
                        _2397 = true;
                    }
                    bool _2403;
                    if (!_2397)
                    {
                        _2403 = _2389 > ShadowUniforms.casterTile[_2379].z;
                    }
                    else
                    {
                        _2403 = true;
                    }
                    bool _2410;
                    if (!_2403)
                    {
                        _2410 = _2388.y > ShadowUniforms.casterTile[_2379].w;
                    }
                    else
                    {
                        _2410 = true;
                    }
                    if (_2410)
                    {
                        _2350 = _2349;
                        _2349 = _2350;
                        _2352 = _2353;
                        _2354 = _2355;
                        continue;
                    }
                    float _2418 = (_2251 - ShadowUniforms.casterFade[_2379].x) * ShadowUniforms.casterFade[_2379].y;
                    bool _2423;
                    if ((isunordered(_2418, 0.0) || _2418 >= 0.0))
                    {
                        _2423 = _2418 > 1.0;
                    }
                    else
                    {
                        _2423 = true;
                    }
                    if (_2423)
                    {
                        _2350 = _2349;
                        _2349 = _2350;
                        _2352 = _2353;
                        _2354 = _2355;
                        continue;
                    }
                    float _2434 = (ShadowUniforms.casterFade[_2379].z * (1.0 - _2418)) * fast::clamp(((ShadowUniforms.casterFade[_2379].w - _2338) * 10.0) + 0.5, 0.0, 1.0);
                    if ((1.0 - _2434) >= _2349)
                    {
                        _2350 = _2349;
                        _2349 = _2350;
                        _2352 = _2353;
                        _2354 = _2355;
                        continue;
                    }
                    float2 _2439 = floor(_2388);
                    float2 _2440 = _2388 - _2439;
                    float _2442;
                    _2442 = 0.0;
                    float _2443;
                    for (int _2445 = 0; _2445 < 4; _2442 = _2443, _2445++)
                    {
                        _2443 = _2442;
                        float _2451;
                        for (int _2453 = 0; _2453 < 4; _2443 = _2451, _2453++)
                        {
                            float _2496;
                            if (texture3.read(uint2(int3(int2(_2439 + float2(float(_2453 - 1), float(_2445 - 1))), 0).xy), 0).x < _2347)
                            {
                                float _2477 = _2440.x;
                                float _2485;
                                if (_2453 == 0)
                                {
                                    _2485 = 1.0 - _2477;
                                }
                                else
                                {
                                    _2485 = (_2453 == 3) ? _2477 : 1.0;
                                }
                                float _2486 = _2440.y;
                                float _2494;
                                if (_2445 == 0)
                                {
                                    _2494 = 1.0 - _2486;
                                }
                                else
                                {
                                    _2494 = (_2445 == 3) ? _2486 : 1.0;
                                }
                                _2496 = _2485 * _2494;
                            }
                            else
                            {
                                _2496 = 0.0;
                            }
                            _2451 = _2443 + _2496;
                        }
                    }
                    _2350 = precise::min(_2349, 1.0 - (_2434 * (_2442 * 0.111111111938953399658203125)));
                    _2349 = _2350;
                    _2352 = _2353;
                    _2354 = _2355;
                    continue;
                }
                else
                {
                    break;
                }
            }
            _2501 = _2349;
            break;
        } while(false);
        float3 _2503 = _2188.xyz * _2501;
        _2505 = float4(_2503.x, _2503.y, _2503.z, _2188.w);
        _2506 = _2501;
    }
    else
    {
        _2505 = _2188;
        _2506 = 1.0;
    }
    bool _2515;
    if ((isunordered(PixelUniforms.water.x, 0.0) || PixelUniforms.water.x <= 0.0))
    {
        _2515 = PixelUniforms.waterFlags.w != 0;
    }
    else
    {
        _2515 = true;
    }
    float2 _3155;
    if (_2515)
    {
        uint _2541;
        uint _2542;
        if (_735)
        {
            uint2 _2538 = uint2(texture0.get_width(), texture0.get_height());
            _2541 = _2538.y;
            _2542 = _2538.x;
        }
        else
        {
            uint _2534;
            uint _2535;
            if (_1203)
            {
                uint2 _2531 = uint2(texture1.get_width(), texture1.get_height());
                _2534 = _2531.y;
                _2535 = _2531.x;
            }
            else
            {
                uint2 _2526 = uint2(texture2.get_width(), texture2.get_height());
                _2534 = _2526.y;
                _2535 = _2526.x;
            }
            _2541 = _2534;
            _2542 = _2535;
        }
        bool _2580;
        float2 _2547 = float2(1.0) / precise::max(float2(float(_2542), float(_2541)), float2(1.0));
        float4 _2747;
        do
        {
            bool _2555;
            if (_704)
            {
                _2555 = _701 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2555 = false;
            }
            float2 _2566;
            if (_2555)
            {
                _2566 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
            }
            else
            {
                _2566 = float2(0.0);
            }
            float2 _2575;
            float4 _2727;
            do
            {
                _2575 = _143[PixelUniforms.waterFlags.x].xy / float2((_143[PixelUniforms.waterFlags.x].w != 0.0) ? _143[PixelUniforms.waterFlags.x].w : 1.0);
                float2 _2576 = _2575 + (_698 + _2566);
                _2580 = (_764 & (1 << (PixelUniforms.waterFlags.x & 31))) != 0;
                if (_2580)
                {
                    uint _2606;
                    uint _2607;
                    if (_735)
                    {
                        uint2 _2603 = uint2(texture0.get_width(), texture0.get_height());
                        _2606 = _2603.y;
                        _2607 = _2603.x;
                    }
                    else
                    {
                        uint _2599;
                        uint _2600;
                        if (_1203)
                        {
                            uint2 _2596 = uint2(texture1.get_width(), texture1.get_height());
                            _2599 = _2596.y;
                            _2600 = _2596.x;
                        }
                        else
                        {
                            uint2 _2591 = uint2(texture2.get_width(), texture2.get_height());
                            _2599 = _2591.y;
                            _2600 = _2591.x;
                        }
                        _2606 = _2599;
                        _2607 = _2600;
                    }
                    float2 _2610 = float2(float(_2607), float(_2606));
                    float2 _2612 = (_2576 * _2610) - float2(0.5);
                    float2 _2613 = fract(_2612);
                    float2 _2614 = _2612 - _2613;
                    float2 _2615 = _2613 * _2613;
                    float2 _2616 = _2615 * _2613;
                    float2 _2617 = _2613 * 3.0;
                    float2 _2619 = _2615 * 3.0;
                    float2 _2625 = _2616 * 3.0;
                    float2 _2627 = ((float2(4.0) - (_2615 * 6.0)) + _2625) * float2(0.16666667163372039794921875);
                    float2 _2632 = _2616 * float2(0.16666667163372039794921875);
                    float2 _2633 = ((((float2(1.0) - _2617) + _2619) - _2616) * float2(0.16666667163372039794921875)) + _2627;
                    float2 _2634 = ((((float2(1.0) + _2617) + _2619) - _2625) * float2(0.16666667163372039794921875)) + _2632;
                    float2 _2638 = ((_2614 - float2(0.5)) + (_2627 / _2633)) / _2610;
                    float2 _2642 = ((_2614 + float2(1.5)) + (_2632 / _2634)) / _2610;
                    float4 _2657;
                    do
                    {
                        if (_735)
                        {
                            _2657 = texture0.sample(texture0Smplr, _2638);
                            break;
                        }
                        if (_1203)
                        {
                            _2657 = texture1.sample(texture1Smplr, _2638);
                            break;
                        }
                        _2657 = texture2.sample(texture2Smplr, _2638);
                        break;
                    } while(false);
                    float _2658 = _2633.x;
                    float2 _2661 = float2(_2642.x, _2638.y);
                    float4 _2674;
                    do
                    {
                        if (_735)
                        {
                            _2674 = texture0.sample(texture0Smplr, _2661);
                            break;
                        }
                        if (_1203)
                        {
                            _2674 = texture1.sample(texture1Smplr, _2661);
                            break;
                        }
                        _2674 = texture2.sample(texture2Smplr, _2661);
                        break;
                    } while(false);
                    float _2675 = _2634.x;
                    float2 _2681 = float2(_2638.x, _2642.y);
                    float4 _2694;
                    do
                    {
                        if (_735)
                        {
                            _2694 = texture0.sample(texture0Smplr, _2681);
                            break;
                        }
                        if (_1203)
                        {
                            _2694 = texture1.sample(texture1Smplr, _2681);
                            break;
                        }
                        _2694 = texture2.sample(texture2Smplr, _2681);
                        break;
                    } while(false);
                    float4 _2708;
                    do
                    {
                        if (_735)
                        {
                            _2708 = texture0.sample(texture0Smplr, _2642);
                            break;
                        }
                        if (_1203)
                        {
                            _2708 = texture1.sample(texture1Smplr, _2642);
                            break;
                        }
                        _2708 = texture2.sample(texture2Smplr, _2642);
                        break;
                    } while(false);
                    _2727 = (((_2657 * _2658) + (_2674 * _2675)) * _2633.y) + (((_2694 * _2658) + (_2708 * _2675)) * _2634.y);
                    break;
                }
                float4 _2726;
                do
                {
                    if (_735)
                    {
                        _2726 = texture0.sample(texture0Smplr, _2576);
                        break;
                    }
                    if (_1203)
                    {
                        _2726 = texture1.sample(texture1Smplr, _2576);
                        break;
                    }
                    _2726 = texture2.sample(texture2Smplr, _2576);
                    break;
                } while(false);
                _2727 = _2726;
                break;
            } while(false);
            bool _2731;
            if (_704)
            {
                _2731 = _701 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2731 = false;
            }
            if (_2731)
            {
                _2747 = mix(_2727, texture4.sample(texture4Smplr, ((_2575 + _698) + (PixelUniforms.waterDrift.xy * (1.0 - PixelUniforms.waterFrame.x)))), float4(PixelUniforms.waterFrame.x));
                break;
            }
            _2747 = _2727;
            break;
        } while(false);
        float _2749 = dot(_2747.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625));
        float2 _2754 = _698 + float2(2.0 * _2547.x, 0.0);
        float4 _2948;
        do
        {
            bool _2760;
            if (_704)
            {
                _2760 = _701 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2760 = false;
            }
            float2 _2771;
            if (_2760)
            {
                _2771 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
            }
            else
            {
                _2771 = float2(0.0);
            }
            float2 _2780;
            float4 _2928;
            do
            {
                _2780 = _143[PixelUniforms.waterFlags.x].xy / float2((_143[PixelUniforms.waterFlags.x].w != 0.0) ? _143[PixelUniforms.waterFlags.x].w : 1.0);
                float2 _2781 = _2780 + (_2754 + _2771);
                if (_2580)
                {
                    uint _2807;
                    uint _2808;
                    if (_735)
                    {
                        uint2 _2804 = uint2(texture0.get_width(), texture0.get_height());
                        _2807 = _2804.y;
                        _2808 = _2804.x;
                    }
                    else
                    {
                        uint _2800;
                        uint _2801;
                        if (_1203)
                        {
                            uint2 _2797 = uint2(texture1.get_width(), texture1.get_height());
                            _2800 = _2797.y;
                            _2801 = _2797.x;
                        }
                        else
                        {
                            uint2 _2792 = uint2(texture2.get_width(), texture2.get_height());
                            _2800 = _2792.y;
                            _2801 = _2792.x;
                        }
                        _2807 = _2800;
                        _2808 = _2801;
                    }
                    float2 _2811 = float2(float(_2808), float(_2807));
                    float2 _2813 = (_2781 * _2811) - float2(0.5);
                    float2 _2814 = fract(_2813);
                    float2 _2815 = _2813 - _2814;
                    float2 _2816 = _2814 * _2814;
                    float2 _2817 = _2816 * _2814;
                    float2 _2818 = _2814 * 3.0;
                    float2 _2820 = _2816 * 3.0;
                    float2 _2826 = _2817 * 3.0;
                    float2 _2828 = ((float2(4.0) - (_2816 * 6.0)) + _2826) * float2(0.16666667163372039794921875);
                    float2 _2833 = _2817 * float2(0.16666667163372039794921875);
                    float2 _2834 = ((((float2(1.0) - _2818) + _2820) - _2817) * float2(0.16666667163372039794921875)) + _2828;
                    float2 _2835 = ((((float2(1.0) + _2818) + _2820) - _2826) * float2(0.16666667163372039794921875)) + _2833;
                    float2 _2839 = ((_2815 - float2(0.5)) + (_2828 / _2834)) / _2811;
                    float2 _2843 = ((_2815 + float2(1.5)) + (_2833 / _2835)) / _2811;
                    float4 _2858;
                    do
                    {
                        if (_735)
                        {
                            _2858 = texture0.sample(texture0Smplr, _2839);
                            break;
                        }
                        if (_1203)
                        {
                            _2858 = texture1.sample(texture1Smplr, _2839);
                            break;
                        }
                        _2858 = texture2.sample(texture2Smplr, _2839);
                        break;
                    } while(false);
                    float _2859 = _2834.x;
                    float2 _2862 = float2(_2843.x, _2839.y);
                    float4 _2875;
                    do
                    {
                        if (_735)
                        {
                            _2875 = texture0.sample(texture0Smplr, _2862);
                            break;
                        }
                        if (_1203)
                        {
                            _2875 = texture1.sample(texture1Smplr, _2862);
                            break;
                        }
                        _2875 = texture2.sample(texture2Smplr, _2862);
                        break;
                    } while(false);
                    float _2876 = _2835.x;
                    float2 _2882 = float2(_2839.x, _2843.y);
                    float4 _2895;
                    do
                    {
                        if (_735)
                        {
                            _2895 = texture0.sample(texture0Smplr, _2882);
                            break;
                        }
                        if (_1203)
                        {
                            _2895 = texture1.sample(texture1Smplr, _2882);
                            break;
                        }
                        _2895 = texture2.sample(texture2Smplr, _2882);
                        break;
                    } while(false);
                    float4 _2909;
                    do
                    {
                        if (_735)
                        {
                            _2909 = texture0.sample(texture0Smplr, _2843);
                            break;
                        }
                        if (_1203)
                        {
                            _2909 = texture1.sample(texture1Smplr, _2843);
                            break;
                        }
                        _2909 = texture2.sample(texture2Smplr, _2843);
                        break;
                    } while(false);
                    _2928 = (((_2858 * _2859) + (_2875 * _2876)) * _2834.y) + (((_2895 * _2859) + (_2909 * _2876)) * _2835.y);
                    break;
                }
                float4 _2927;
                do
                {
                    if (_735)
                    {
                        _2927 = texture0.sample(texture0Smplr, _2781);
                        break;
                    }
                    if (_1203)
                    {
                        _2927 = texture1.sample(texture1Smplr, _2781);
                        break;
                    }
                    _2927 = texture2.sample(texture2Smplr, _2781);
                    break;
                } while(false);
                _2928 = _2927;
                break;
            } while(false);
            bool _2932;
            if (_704)
            {
                _2932 = _701 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2932 = false;
            }
            if (_2932)
            {
                _2948 = mix(_2928, texture4.sample(texture4Smplr, ((_2780 + _2754) + (PixelUniforms.waterDrift.xy * (1.0 - PixelUniforms.waterFrame.x)))), float4(PixelUniforms.waterFrame.x));
                break;
            }
            _2948 = _2928;
            break;
        } while(false);
        float2 _2955 = _698 + float2(0.0, 2.0 * _2547.y);
        float4 _3149;
        do
        {
            bool _2961;
            if (_704)
            {
                _2961 = _701 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2961 = false;
            }
            float2 _2972;
            if (_2961)
            {
                _2972 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
            }
            else
            {
                _2972 = float2(0.0);
            }
            float2 _2981;
            float4 _3129;
            do
            {
                _2981 = _143[PixelUniforms.waterFlags.x].xy / float2((_143[PixelUniforms.waterFlags.x].w != 0.0) ? _143[PixelUniforms.waterFlags.x].w : 1.0);
                float2 _2982 = _2981 + (_2955 + _2972);
                if (_2580)
                {
                    uint _3008;
                    uint _3009;
                    if (_735)
                    {
                        uint2 _3005 = uint2(texture0.get_width(), texture0.get_height());
                        _3008 = _3005.y;
                        _3009 = _3005.x;
                    }
                    else
                    {
                        uint _3001;
                        uint _3002;
                        if (_1203)
                        {
                            uint2 _2998 = uint2(texture1.get_width(), texture1.get_height());
                            _3001 = _2998.y;
                            _3002 = _2998.x;
                        }
                        else
                        {
                            uint2 _2993 = uint2(texture2.get_width(), texture2.get_height());
                            _3001 = _2993.y;
                            _3002 = _2993.x;
                        }
                        _3008 = _3001;
                        _3009 = _3002;
                    }
                    float2 _3012 = float2(float(_3009), float(_3008));
                    float2 _3014 = (_2982 * _3012) - float2(0.5);
                    float2 _3015 = fract(_3014);
                    float2 _3016 = _3014 - _3015;
                    float2 _3017 = _3015 * _3015;
                    float2 _3018 = _3017 * _3015;
                    float2 _3019 = _3015 * 3.0;
                    float2 _3021 = _3017 * 3.0;
                    float2 _3027 = _3018 * 3.0;
                    float2 _3029 = ((float2(4.0) - (_3017 * 6.0)) + _3027) * float2(0.16666667163372039794921875);
                    float2 _3034 = _3018 * float2(0.16666667163372039794921875);
                    float2 _3035 = ((((float2(1.0) - _3019) + _3021) - _3018) * float2(0.16666667163372039794921875)) + _3029;
                    float2 _3036 = ((((float2(1.0) + _3019) + _3021) - _3027) * float2(0.16666667163372039794921875)) + _3034;
                    float2 _3040 = ((_3016 - float2(0.5)) + (_3029 / _3035)) / _3012;
                    float2 _3044 = ((_3016 + float2(1.5)) + (_3034 / _3036)) / _3012;
                    float4 _3059;
                    do
                    {
                        if (_735)
                        {
                            _3059 = texture0.sample(texture0Smplr, _3040);
                            break;
                        }
                        if (_1203)
                        {
                            _3059 = texture1.sample(texture1Smplr, _3040);
                            break;
                        }
                        _3059 = texture2.sample(texture2Smplr, _3040);
                        break;
                    } while(false);
                    float _3060 = _3035.x;
                    float2 _3063 = float2(_3044.x, _3040.y);
                    float4 _3076;
                    do
                    {
                        if (_735)
                        {
                            _3076 = texture0.sample(texture0Smplr, _3063);
                            break;
                        }
                        if (_1203)
                        {
                            _3076 = texture1.sample(texture1Smplr, _3063);
                            break;
                        }
                        _3076 = texture2.sample(texture2Smplr, _3063);
                        break;
                    } while(false);
                    float _3077 = _3036.x;
                    float2 _3083 = float2(_3040.x, _3044.y);
                    float4 _3096;
                    do
                    {
                        if (_735)
                        {
                            _3096 = texture0.sample(texture0Smplr, _3083);
                            break;
                        }
                        if (_1203)
                        {
                            _3096 = texture1.sample(texture1Smplr, _3083);
                            break;
                        }
                        _3096 = texture2.sample(texture2Smplr, _3083);
                        break;
                    } while(false);
                    float4 _3110;
                    do
                    {
                        if (_735)
                        {
                            _3110 = texture0.sample(texture0Smplr, _3044);
                            break;
                        }
                        if (_1203)
                        {
                            _3110 = texture1.sample(texture1Smplr, _3044);
                            break;
                        }
                        _3110 = texture2.sample(texture2Smplr, _3044);
                        break;
                    } while(false);
                    _3129 = (((_3059 * _3060) + (_3076 * _3077)) * _3035.y) + (((_3096 * _3060) + (_3110 * _3077)) * _3036.y);
                    break;
                }
                float4 _3128;
                do
                {
                    if (_735)
                    {
                        _3128 = texture0.sample(texture0Smplr, _2982);
                        break;
                    }
                    if (_1203)
                    {
                        _3128 = texture1.sample(texture1Smplr, _2982);
                        break;
                    }
                    _3128 = texture2.sample(texture2Smplr, _2982);
                    break;
                } while(false);
                _3129 = _3128;
                break;
            } while(false);
            bool _3133;
            if (_704)
            {
                _3133 = _701 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _3133 = false;
            }
            if (_3133)
            {
                _3149 = mix(_3129, texture4.sample(texture4Smplr, ((_2981 + _2955) + (PixelUniforms.waterDrift.xy * (1.0 - PixelUniforms.waterFrame.x)))), float4(PixelUniforms.waterFrame.x));
                break;
            }
            _3149 = _3129;
            break;
        } while(false);
        _3155 = float2(dot(_2948.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)) - _2749, dot(_3149.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)) - _2749);
    }
    else
    {
        _3155 = float2(0.0);
    }
    float4 _3272;
    if (PixelUniforms.waterFlags.w != 0)
    {
        float2 _3168 = _143[PixelUniforms.waterFlags.x].xy / float2((_143[PixelUniforms.waterFlags.x].w != 0.0) ? _143[PixelUniforms.waterFlags.x].w : 1.0);
        float2 _3169 = dfdx(_3168);
        float2 _3170 = dfdy(_3168);
        float3 _3174 = cross(_154, PixelUniforms.waterUp.xyz);
        float3 _3175 = cross(PixelUniforms.waterUp.xyz, _153);
        float _3176 = dot(_153, _3174);
        float3 _3234;
        if (abs(_3176) > 9.9999999600419720025001879548654e-13)
        {
            float3 _3186 = float3(_3176);
            uint _3217;
            uint _3218;
            if (_735)
            {
                uint2 _3214 = uint2(texture0.get_width(), texture0.get_height());
                _3217 = _3214.y;
                _3218 = _3214.x;
            }
            else
            {
                uint _3210;
                uint _3211;
                if (_1203)
                {
                    uint2 _3207 = uint2(texture1.get_width(), texture1.get_height());
                    _3210 = _3207.y;
                    _3211 = _3207.x;
                }
                else
                {
                    uint2 _3202 = uint2(texture2.get_width(), texture2.get_height());
                    _3210 = _3202.y;
                    _3211 = _3202.x;
                }
                _3217 = _3210;
                _3218 = _3211;
            }
            float2 _3225 = _3155 / ((float2(1.0) / precise::max(float2(float(_3218), float(_3217)), float2(1.0))) * 2.0);
            _3234 = (((((_3174 * _3169.x) + (_3175 * _3170.x)) / _3186) * _3225.x) + ((((_3174 * _3169.y) + (_3175 * _3170.y)) / _3186) * _3225.y)) * PixelUniforms.waterWave.z;
        }
        else
        {
            _3234 = float3(0.0);
        }
        float3 _3236 = fast::normalize(PixelUniforms.waterUp.xyz - _3234);
        float3 _3238 = fast::normalize(-in.in_var_TEXCOORD5.xyz);
        float3 _3243 = fast::normalize(PixelUniforms.waterSun.xyz + _3238);
        float3 _3270 = fast::clamp(_2505.xyz + (PixelUniforms.waterSunColor.xyz * ((((powr(fast::clamp(dot(_3236, _3243), 0.0, 1.0), PixelUniforms.waterWave.w) * (0.0199999995529651641845703125 + (0.980000019073486328125 * powr(1.0 - fast::clamp(dot(_3243, _3238), 0.0, 1.0), 5.0)))) * fast::clamp(dot(_3236, PixelUniforms.waterSun.xyz) * 4.0, 0.0, 1.0)) * PixelUniforms.waterSun.w) * _2506)), float3(0.0), float3(1.0));
        _3272 = float4(_3270.x, _3270.y, _3270.z, _2505.w);
    }
    else
    {
        _3272 = _2505;
    }
    float4 _3288;
    if (PixelUniforms.pixelFlags.x != 0)
    {
        float3 _3286 = mix(PixelUniforms.fogColor.xyz, _3272.xyz, float3(fast::clamp(in.in_var_TEXCOORD1.w, 0.0, 1.0)));
        _3288 = float4(_3286.x, _3286.y, _3286.z, _3272.w);
    }
    else
    {
        _3288 = _3272;
    }
    float4 _3352;
    if (PixelUniforms.water.x > 0.0)
    {
        float4 _3306 = texture2.sample(texture2Smplr, ((gl_FragCoord.xy * PixelUniforms.water.yz) + (_3155 * (PixelUniforms.water.w / precise::max(in.in_var_TEXCOORD5.z, 1.0)))));
        float3 _3307 = _3306.xyz;
        float _3320 = (0.0199999995529651641845703125 + (0.980000019073486328125 * powr(1.0 - fast::clamp(abs(dot(PixelUniforms.waterPlane.xyz, fast::normalize(-in.in_var_TEXCOORD5.xyz))), 0.0, 1.0), 5.0))) * PixelUniforms.water.x;
        float4 _3351;
        if (PixelUniforms.waterFlags.y != 0)
        {
            float _3334 = (_3288.w + _3320) - (_3288.w * _3320);
            float3 _3348;
            if (_3334 > 0.0)
            {
                _3348 = ((_3288.xyz * (_3288.w * (1.0 - _3320))) + (_3307 * _3320)) / float3(_3334);
            }
            else
            {
                _3348 = _3288.xyz;
            }
            float4 _3349 = float4(_3348.x, _3348.y, _3348.z, _3288.w);
            _3349.w = _3334;
            _3351 = _3349;
        }
        else
        {
            float3 _3329 = mix(_3288.xyz, _3307, float3(_3320));
            _3351 = float4(_3329.x, _3329.y, _3329.z, _3288.w);
        }
        _3352 = _3351;
    }
    else
    {
        _3352 = _3288;
    }
    float4 _3410;
    if (PixelUniforms.coverage.z != 0)
    {
        float _3382 = fast::clamp(((PixelUniforms.soft.y / (texture3.read(uint2(int3(int2(gl_FragCoord.xy), 0).xy), 0).x - PixelUniforms.soft.x)) - (PixelUniforms.soft.y / (gl_FragCoord.z - PixelUniforms.soft.x))) * PixelUniforms.soft.z, 0.0, 1.0);
        float4 _3409;
        if (PixelUniforms.coverage.z == 1)
        {
            float4 _3408 = _3352;
            _3408.w = _3352.w * _3382;
            _3409 = _3408;
        }
        else
        {
            float4 _3405;
            if (PixelUniforms.coverage.z == 2)
            {
                _3405 = _3352 * _3382;
            }
            else
            {
                float4 _3403;
                if (PixelUniforms.coverage.z == 3)
                {
                    float3 _3401 = mix(float3(1.0), _3352.xyz, float3(_3382));
                    _3403 = float4(_3401.x, _3401.y, _3401.z, _3352.w);
                }
                else
                {
                    float3 _3397 = mix(float3(0.5), _3352.xyz, float3(_3382));
                    _3403 = float4(_3397.x, _3397.y, _3397.z, _3352.w);
                }
                _3405 = _3403;
            }
            _3409 = _3405;
        }
        _3410 = _3409;
    }
    else
    {
        _3410 = _3352;
    }
    out.out_var_SV_Target = _3410;
    return out;
}

