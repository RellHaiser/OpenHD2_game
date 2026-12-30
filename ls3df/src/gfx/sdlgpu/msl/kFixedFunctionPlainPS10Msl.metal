#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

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
    float4 lightX;
    float4 lightY;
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

struct PSMain_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct PSMain_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
    float4 in_var_TEXCOORD6 [[user(locn6)]];
};

fragment PSMain_out PSMain(PSMain_in in [[stage_in]], constant type_PixelUniforms& PixelUniforms [[buffer(0)]], constant type_LightingUniforms& LightingUniforms [[buffer(1)]], constant type_ShadowUniforms& ShadowUniforms [[buffer(2)]], texture2d<float> texture0 [[texture(0)]], texture2d<float> texture3 [[texture(3)]], texture2d<float> texture5 [[texture(5)]], texture2d<float> texture6 [[texture(6)]], sampler texture0Smplr [[sampler(0)]], sampler texture3Smplr [[sampler(3)]], sampler texture5Smplr [[sampler(5)]], sampler texture6Smplr [[sampler(6)]])
{
    PSMain_out out = {};
    float3 _103 = dfdx(in.in_var_TEXCOORD5.xyz);
    float3 _104 = dfdy(in.in_var_TEXCOORD5.xyz);
    float3 _115;
    if (dot(in.in_var_TEXCOORD6.xyz, in.in_var_TEXCOORD6.xyz) > 0.0)
    {
        _115 = fast::normalize(in.in_var_TEXCOORD6.xyz) * in.in_var_TEXCOORD6.w;
    }
    else
    {
        _115 = float3(0.0);
    }
    float2 _122 = in.in_var_TEXCOORD2.xy / float2((in.in_var_TEXCOORD2.w != 0.0) ? in.in_var_TEXCOORD2.w : 1.0);
    bool _130;
    if (PixelUniforms.surfaceMaps.x != 0)
    {
        _130 = dot(_115, _115) > 0.0;
    }
    else
    {
        _130 = false;
    }
    float3 _185;
    if (_130)
    {
        float3 _133 = fast::normalize(in.in_var_TEXCOORD6.xyz);
        float3 _181;
        do
        {
            float2 _136 = dfdx(_122);
            float2 _137 = dfdy(_122);
            float4 _139 = texture5.sample(texture5Smplr, _122);
            float2 _142 = (_139.xy * 2.0) - float2(1.0);
            float3 _143 = cross(_104, _133);
            float3 _144 = cross(_133, _103);
            float _147 = (dot(_103, _143) < 0.0) ? (-1.0) : 1.0;
            float3 _153 = ((_143 * _136.x) + (_144 * _137.x)) * _147;
            float3 _159 = ((_143 * _136.y) + (_144 * _137.y)) * _147;
            float _162 = precise::max(dot(_153, _153), dot(_159, _159));
            if (_162 <= 0.0)
            {
                _181 = _133;
                break;
            }
            _181 = fast::normalize((((_153 * _142.x) + (_159 * _142.y)) * (1.0 / sqrt(_162))) + (_133 * sqrt(fast::clamp(1.0 - dot(_142, _142), 0.0, 1.0))));
            break;
        } while(false);
        _185 = _181 * in.in_var_TEXCOORD6.w;
    }
    else
    {
        _185 = _115;
    }
    float4 _208;
    if (PixelUniforms.surfaceMaps.y != 0)
    {
        float4 _192 = texture6.sample(texture6Smplr, _122);
        float4 _207;
        if (PixelUniforms.surfaceMaps.y == 2)
        {
            float4 _206 = _192;
            _206.w = exp2(1.0 + (10.0 * _192.w));
            _207 = _206;
        }
        else
        {
            float4 _201 = _192;
            _201.w = (LightingUniforms.lighting.materialPower.x > 1.0) ? LightingUniforms.lighting.materialPower.x : 32.0;
            _207 = _201;
        }
        _208 = _207;
    }
    else
    {
        _208 = float4(0.0);
    }
    float4 _214 = float4(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD5.w);
    float4 _239;
    do
    {
        bool _228;
        if (LightingUniforms.lighting.materialSource.x == 1)
        {
            _228 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
        }
        else
        {
            _228 = false;
        }
        if (_228)
        {
            _239 = in.in_var_TEXCOORD0;
            break;
        }
        bool _236;
        if (LightingUniforms.lighting.materialSource.x == 2)
        {
            _236 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
        }
        else
        {
            _236 = false;
        }
        if (_236)
        {
            _239 = _214;
            break;
        }
        _239 = LightingUniforms.lighting.materialDiffuse;
        break;
    } while(false);
    float4 _262;
    do
    {
        bool _251;
        if (LightingUniforms.lighting.materialSource.y == 1)
        {
            _251 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
        }
        else
        {
            _251 = false;
        }
        if (_251)
        {
            _262 = in.in_var_TEXCOORD0;
            break;
        }
        bool _259;
        if (LightingUniforms.lighting.materialSource.y == 2)
        {
            _259 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
        }
        else
        {
            _259 = false;
        }
        if (_259)
        {
            _262 = _214;
            break;
        }
        _262 = LightingUniforms.lighting.materialSpecular;
        break;
    } while(false);
    float4 _285;
    do
    {
        bool _274;
        if (LightingUniforms.lighting.materialSource.z == 1)
        {
            _274 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
        }
        else
        {
            _274 = false;
        }
        if (_274)
        {
            _285 = in.in_var_TEXCOORD0;
            break;
        }
        bool _282;
        if (LightingUniforms.lighting.materialSource.z == 2)
        {
            _282 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
        }
        else
        {
            _282 = false;
        }
        if (_282)
        {
            _285 = _214;
            break;
        }
        _285 = LightingUniforms.lighting.materialAmbient;
        break;
    } while(false);
    float4 _308;
    do
    {
        bool _297;
        if (LightingUniforms.lighting.materialSource.w == 1)
        {
            _297 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
        }
        else
        {
            _297 = false;
        }
        if (_297)
        {
            _308 = in.in_var_TEXCOORD0;
            break;
        }
        bool _305;
        if (LightingUniforms.lighting.materialSource.w == 2)
        {
            _305 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
        }
        else
        {
            _305 = false;
        }
        if (_305)
        {
            _308 = _214;
            break;
        }
        _308 = LightingUniforms.lighting.materialEmissive;
        break;
    } while(false);
    float3 _313;
    float3 _316;
    float3 _318;
    _313 = float3(0.0);
    _316 = float3(0.0);
    _318 = LightingUniforms.lighting.globalAmbient.xyz;
    float3 _319;
    float3 _314;
    float3 _317;
    for (int _320 = 0; _320 < LightingUniforms.lighting.lightCount.x; _313 = _314, _316 = _317, _318 = _319, _320++)
    {
        int _342 = int(LightingUniforms.lighting.lights[_320].att2_cosTheta_cosPhi_type.w);
        float3 _401;
        float _402;
        if (_342 == 3)
        {
            _401 = -LightingUniforms.lighting.lights[_320].direction.xyz;
            _402 = 1.0;
        }
        else
        {
            float3 _348 = LightingUniforms.lighting.lights[_320].position.xyz - in.in_var_TEXCOORD5.xyz;
            float _349 = length(_348);
            float3 _352 = _348 / float3(precise::max(_349, 9.9999996826552253889678874634872e-21));
            float _372;
            if (_349 > LightingUniforms.lighting.lights[_320].range_falloff_att0_att1.x)
            {
                _372 = 0.0;
            }
            else
            {
                float _365 = (LightingUniforms.lighting.lights[_320].range_falloff_att0_att1.z + (LightingUniforms.lighting.lights[_320].range_falloff_att0_att1.w * _349)) + ((LightingUniforms.lighting.lights[_320].att2_cosTheta_cosPhi_type.x * _349) * _349);
                float _371;
                if (_365 > 0.0)
                {
                    _371 = 1.0 / _365;
                }
                else
                {
                    _371 = 1.0;
                }
                _372 = _371;
            }
            float _398;
            if (_342 == 2)
            {
                float _378 = dot(-_352, LightingUniforms.lighting.lights[_320].direction.xyz);
                float _396;
                if (_378 > LightingUniforms.lighting.lights[_320].att2_cosTheta_cosPhi_type.y)
                {
                    _396 = 1.0;
                }
                else
                {
                    float _395;
                    if (_378 <= LightingUniforms.lighting.lights[_320].att2_cosTheta_cosPhi_type.z)
                    {
                        _395 = 0.0;
                    }
                    else
                    {
                        _395 = powr(fast::clamp((_378 - LightingUniforms.lighting.lights[_320].att2_cosTheta_cosPhi_type.z) / (LightingUniforms.lighting.lights[_320].att2_cosTheta_cosPhi_type.y - LightingUniforms.lighting.lights[_320].att2_cosTheta_cosPhi_type.z), 0.0, 1.0), LightingUniforms.lighting.lights[_320].range_falloff_att0_att1.y);
                    }
                    _396 = _395;
                }
                _398 = _372 * _396;
            }
            else
            {
                _398 = _372;
            }
            _401 = _352;
            _402 = _398;
        }
        _319 = _318 + (LightingUniforms.lighting.lights[_320].ambient.xyz * _402);
        float _405 = dot(_185, _401);
        if (_405 > 0.0)
        {
            float3 _465;
            if (_208.w > 0.0)
            {
                float _456 = dot(fast::normalize(_185), fast::normalize(fast::normalize(-in.in_var_TEXCOORD5.xyz) + _401));
                float3 _464;
                if (_456 > 0.0)
                {
                    _464 = _313 + (LightingUniforms.lighting.lights[_320].diffuse.xyz * (powr(_456, _208.w) * _402));
                }
                else
                {
                    _464 = _313;
                }
                _465 = _464;
            }
            else
            {
                float3 _450;
                if ((LightingUniforms.lighting.lightCount.y & 32) != 0)
                {
                    float3 _429;
                    if ((LightingUniforms.lighting.lightCount.y & 16) != 0)
                    {
                        _429 = fast::normalize(-in.in_var_TEXCOORD5.xyz);
                    }
                    else
                    {
                        _429 = float3(0.0, 0.0, -1.0);
                    }
                    float _432 = dot(_185, fast::normalize(_429 + _401));
                    bool _439;
                    if (_432 > 0.0)
                    {
                        _439 = LightingUniforms.lighting.materialPower.x > 0.0;
                    }
                    else
                    {
                        _439 = false;
                    }
                    float3 _449;
                    if (_439)
                    {
                        _449 = _313 + (LightingUniforms.lighting.lights[_320].specular.xyz * (powr(_432, LightingUniforms.lighting.materialPower.x) * _402));
                    }
                    else
                    {
                        _449 = _313;
                    }
                    _450 = _449;
                }
                else
                {
                    _450 = _313;
                }
                _465 = _450;
            }
            _314 = _465;
            _317 = _316 + (LightingUniforms.lighting.lights[_320].diffuse.xyz * (_405 * _402));
        }
        else
        {
            _314 = _313;
            _317 = _316;
        }
    }
    float4 _507;
    if (_208.w > 0.0)
    {
        _507 = float4(fast::clamp((_208.xyz * _313) * (2.0 * fast::clamp(precise::max(_239.x, precise::max(_239.y, _239.z)), 0.0, 1.0)), float3(0.0), float3(1.0)), 0.0);
    }
    else
    {
        _507 = float4(fast::clamp(_262.xyz * _313, float3(0.0), float3(1.0)), 0.0);
    }
    float4 _515 = texture0.sample(texture0Smplr, (in.in_var_TEXCOORD2.xy / float2((in.in_var_TEXCOORD2.w != 0.0) ? in.in_var_TEXCOORD2.w : 1.0)));
    float4 _516 = _515 * float4(fast::clamp(((_285.xyz * _318) + (_239.xyz * _316)) + _308.xyz, float3(0.0), float3(1.0)), fast::clamp(_239.w, 0.0, 1.0));
    float4 _523 = fast::clamp(float4((_516 * 2.0).xyz, _516.w), float4(0.0), float4(1.0));
    float4 _533;
    if (PixelUniforms.pixelFlags.y != 0)
    {
        float3 _531 = fast::clamp(_523.xyz + _507.xyz, float3(0.0), float3(1.0));
        _533 = float4(_531.x, _531.y, _531.z, _523.w);
    }
    else
    {
        _533 = _523;
    }
    float _535 = fwidth(_533.w);
    float4 _587;
    if (PixelUniforms.coverage.x != 0)
    {
        float _582 = fast::clamp(((_533.w - (float(PixelUniforms.pixelFlags.w) * 0.0039215688593685626983642578125)) / precise::max(_535, 9.9999997473787516355514526367188e-05)) + 0.5, 0.0, 1.0);
        float4 _583 = _533;
        _583.w = _582;
        if (_582 <= 0.0)
        {
            discard_fragment();
        }
        _587 = _583;
    }
    else
    {
        bool _571;
        if (PixelUniforms.pixelFlags.z != 0)
        {
            int _553 = int(floor((fast::clamp(_533.w, 0.0, 1.0) * 255.0) + 0.5));
            bool _569;
            switch (PixelUniforms.pixelFlags.z)
            {
                case 1:
                {
                    _569 = false;
                    break;
                }
                case 2:
                {
                    _569 = _553 < PixelUniforms.pixelFlags.w;
                    break;
                }
                case 3:
                {
                    _569 = _553 == PixelUniforms.pixelFlags.w;
                    break;
                }
                case 4:
                {
                    _569 = _553 <= PixelUniforms.pixelFlags.w;
                    break;
                }
                case 5:
                {
                    _569 = _553 > PixelUniforms.pixelFlags.w;
                    break;
                }
                case 6:
                {
                    _569 = _553 != PixelUniforms.pixelFlags.w;
                    break;
                }
                case 7:
                {
                    _569 = _553 >= PixelUniforms.pixelFlags.w;
                    break;
                }
                default:
                {
                    _569 = true;
                    break;
                }
            }
            _571 = !_569;
        }
        else
        {
            _571 = false;
        }
        if (_571)
        {
            discard_fragment();
        }
        _587 = _533;
    }
    float _852;
    do
    {
        float4 _593 = float4(in.in_var_TEXCOORD5.xyz, 1.0);
        float _602 = dot(_593, PixelUniforms.shadowRows[2]);
        float3 _603 = float3(dot(_593, PixelUniforms.shadowRows[0]), dot(_593, PixelUniforms.shadowRows[1]), _602);
        float3 _612 = floor((_603 * ShadowUniforms.sliceScale.xyz) + ShadowUniforms.sliceOffset.xyz);
        float _613 = _612.x;
        bool _619;
        if ((isunordered(_613, 0.0) || _613 >= 0.0))
        {
            _619 = _612.y < 0.0;
        }
        else
        {
            _619 = true;
        }
        bool _625;
        if (!_619)
        {
            _625 = _612.z < 0.0;
        }
        else
        {
            _625 = true;
        }
        bool _630;
        if (!_625)
        {
            _630 = _613 > 23.0;
        }
        else
        {
            _630 = true;
        }
        bool _636;
        if (!_630)
        {
            _636 = _612.y > 23.0;
        }
        else
        {
            _636 = true;
        }
        bool _642;
        if (!_636)
        {
            _642 = _612.z > 23.0;
        }
        else
        {
            _642 = true;
        }
        if (_642)
        {
            _852 = 1.0;
            break;
        }
        int _645 = int(_613);
        int _649 = int(_612.y);
        int _653 = int(_612.z);
        int _663 = ((PixelUniforms.shadow.y & ShadowUniforms.slicesXY[_645].x) & ShadowUniforms.slicesXY[_649].z) & ShadowUniforms.slicesZ[_653].x;
        int _671 = ((PixelUniforms.shadow.z & ShadowUniforms.slicesXY[_645].y) & ShadowUniforms.slicesXY[_649].w) & ShadowUniforms.slicesZ[_653].y;
        float3 _672 = cross(_103, _104);
        float _673 = dot(_672, _672);
        float3 _681;
        if (_673 > 0.0)
        {
            _681 = _672 * (1.0 / sqrt(_673));
        }
        else
        {
            _681 = float3(0.0);
        }
        float3 _687;
        if (dot(_681, in.in_var_TEXCOORD5.xyz) > 0.0)
        {
            _687 = -_681;
        }
        else
        {
            _687 = _681;
        }
        float _689 = dot(_687, PixelUniforms.shadowRows[2].xyz);
        float _698 = ((_602 - ShadowUniforms.sun.y) * ShadowUniforms.sun.z) - ShadowUniforms.sun.w;
        float _700;
        _700 = 1.0;
        float _701;
        int _704;
        int _706;
        int _703 = _671;
        int _705 = _663;
        for (;;)
        {
            bool _713;
            if (_705 == 0)
            {
                _713 = _703 != 0;
            }
            else
            {
                _713 = true;
            }
            if (_713)
            {
                int _730;
                if (_705 != 0)
                {
                    _704 = _703;
                    _706 = _705 & (_705 - 1);
                    _730 = int(spvFindLSB(uint(_705)));
                }
                else
                {
                    _704 = _703 & (_703 - 1);
                    _706 = _705;
                    _730 = 32 + int(spvFindLSB(uint(_703)));
                }
                float2 _739 = (_603.xy * ShadowUniforms.casterMap[_730].xy) + ShadowUniforms.casterMap[_730].zw;
                float _740 = _739.x;
                bool _748;
                if ((isunordered(_740, ShadowUniforms.casterTile[_730].x) || _740 >= ShadowUniforms.casterTile[_730].x))
                {
                    _748 = _739.y < ShadowUniforms.casterTile[_730].y;
                }
                else
                {
                    _748 = true;
                }
                bool _754;
                if (!_748)
                {
                    _754 = _740 > ShadowUniforms.casterTile[_730].z;
                }
                else
                {
                    _754 = true;
                }
                bool _761;
                if (!_754)
                {
                    _761 = _739.y > ShadowUniforms.casterTile[_730].w;
                }
                else
                {
                    _761 = true;
                }
                if (_761)
                {
                    _701 = _700;
                    _700 = _701;
                    _703 = _704;
                    _705 = _706;
                    continue;
                }
                float _769 = (_602 - ShadowUniforms.casterFade[_730].x) * ShadowUniforms.casterFade[_730].y;
                bool _774;
                if ((isunordered(_769, 0.0) || _769 >= 0.0))
                {
                    _774 = _769 > 1.0;
                }
                else
                {
                    _774 = true;
                }
                if (_774)
                {
                    _701 = _700;
                    _700 = _701;
                    _703 = _704;
                    _705 = _706;
                    continue;
                }
                float _785 = (ShadowUniforms.casterFade[_730].z * (1.0 - _769)) * fast::clamp(((ShadowUniforms.casterFade[_730].w - _689) * 10.0) + 0.5, 0.0, 1.0);
                if ((1.0 - _785) >= _700)
                {
                    _701 = _700;
                    _700 = _701;
                    _703 = _704;
                    _705 = _706;
                    continue;
                }
                float2 _790 = floor(_739);
                float2 _791 = _739 - _790;
                float _793;
                _793 = 0.0;
                float _794;
                for (int _796 = 0; _796 < 4; _793 = _794, _796++)
                {
                    _794 = _793;
                    float _802;
                    for (int _804 = 0; _804 < 4; _794 = _802, _804++)
                    {
                        float _847;
                        if (texture3.read(uint2(int3(int2(_790 + float2(float(_804 - 1), float(_796 - 1))), 0).xy), 0).x < _698)
                        {
                            float _828 = _791.x;
                            float _836;
                            if (_804 == 0)
                            {
                                _836 = 1.0 - _828;
                            }
                            else
                            {
                                _836 = (_804 == 3) ? _828 : 1.0;
                            }
                            float _837 = _791.y;
                            float _845;
                            if (_796 == 0)
                            {
                                _845 = 1.0 - _837;
                            }
                            else
                            {
                                _845 = (_796 == 3) ? _837 : 1.0;
                            }
                            _847 = _836 * _845;
                        }
                        else
                        {
                            _847 = 0.0;
                        }
                        _802 = _794 + _847;
                    }
                }
                _701 = precise::min(_700, 1.0 - (_785 * (_793 * 0.111111111938953399658203125)));
                _700 = _701;
                _703 = _704;
                _705 = _706;
                continue;
            }
            else
            {
                break;
            }
        }
        _852 = _700;
        break;
    } while(false);
    float3 _854 = _587.xyz * _852;
    float4 _871;
    if (PixelUniforms.pixelFlags.x != 0)
    {
        float3 _869 = mix(PixelUniforms.fogColor.xyz, _854.xyz, float3(fast::clamp(in.in_var_TEXCOORD1.w, 0.0, 1.0)));
        _871 = float4(_869.x, _869.y, _869.z, _587.w);
    }
    else
    {
        _871 = float4(_854.x, _854.y, _854.z, _587.w);
    }
    out.out_var_SV_Target = _871;
    return out;
}

