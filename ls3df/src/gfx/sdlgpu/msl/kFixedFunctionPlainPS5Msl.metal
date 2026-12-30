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

fragment PSMain_out PSMain(PSMain_in in [[stage_in]], constant type_PixelUniforms& PixelUniforms [[buffer(0)]], constant type_LightingUniforms& LightingUniforms [[buffer(1)]], constant type_ShadowUniforms& ShadowUniforms [[buffer(2)]], texture2d<float> texture0 [[texture(0)]], texture2d<float> texture3 [[texture(3)]], sampler texture0Smplr [[sampler(0)]], sampler texture3Smplr [[sampler(3)]])
{
    PSMain_out out = {};
    float3 _98 = dfdx(in.in_var_TEXCOORD5.xyz);
    float3 _99 = dfdy(in.in_var_TEXCOORD5.xyz);
    float3 _110;
    if (dot(in.in_var_TEXCOORD6.xyz, in.in_var_TEXCOORD6.xyz) > 0.0)
    {
        _110 = fast::normalize(in.in_var_TEXCOORD6.xyz) * in.in_var_TEXCOORD6.w;
    }
    else
    {
        _110 = float3(0.0);
    }
    float4 _116 = float4(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD5.w);
    float4 _141;
    do
    {
        bool _130;
        if (LightingUniforms.lighting.materialSource.x == 1)
        {
            _130 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
        }
        else
        {
            _130 = false;
        }
        if (_130)
        {
            _141 = in.in_var_TEXCOORD0;
            break;
        }
        bool _138;
        if (LightingUniforms.lighting.materialSource.x == 2)
        {
            _138 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
        }
        else
        {
            _138 = false;
        }
        if (_138)
        {
            _141 = _116;
            break;
        }
        _141 = LightingUniforms.lighting.materialDiffuse;
        break;
    } while(false);
    float4 _164;
    do
    {
        bool _153;
        if (LightingUniforms.lighting.materialSource.y == 1)
        {
            _153 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
        }
        else
        {
            _153 = false;
        }
        if (_153)
        {
            _164 = in.in_var_TEXCOORD0;
            break;
        }
        bool _161;
        if (LightingUniforms.lighting.materialSource.y == 2)
        {
            _161 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
        }
        else
        {
            _161 = false;
        }
        if (_161)
        {
            _164 = _116;
            break;
        }
        _164 = LightingUniforms.lighting.materialSpecular;
        break;
    } while(false);
    float4 _187;
    do
    {
        bool _176;
        if (LightingUniforms.lighting.materialSource.z == 1)
        {
            _176 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
        }
        else
        {
            _176 = false;
        }
        if (_176)
        {
            _187 = in.in_var_TEXCOORD0;
            break;
        }
        bool _184;
        if (LightingUniforms.lighting.materialSource.z == 2)
        {
            _184 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
        }
        else
        {
            _184 = false;
        }
        if (_184)
        {
            _187 = _116;
            break;
        }
        _187 = LightingUniforms.lighting.materialAmbient;
        break;
    } while(false);
    float4 _210;
    do
    {
        bool _199;
        if (LightingUniforms.lighting.materialSource.w == 1)
        {
            _199 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
        }
        else
        {
            _199 = false;
        }
        if (_199)
        {
            _210 = in.in_var_TEXCOORD0;
            break;
        }
        bool _207;
        if (LightingUniforms.lighting.materialSource.w == 2)
        {
            _207 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
        }
        else
        {
            _207 = false;
        }
        if (_207)
        {
            _210 = _116;
            break;
        }
        _210 = LightingUniforms.lighting.materialEmissive;
        break;
    } while(false);
    float3 _215;
    float3 _218;
    float3 _220;
    _215 = float3(0.0);
    _218 = float3(0.0);
    _220 = LightingUniforms.lighting.globalAmbient.xyz;
    float3 _221;
    float3 _216;
    float3 _219;
    for (int _222 = 0; _222 < LightingUniforms.lighting.lightCount.x; _215 = _216, _218 = _219, _220 = _221, _222++)
    {
        int _244 = int(LightingUniforms.lighting.lights[_222].att2_cosTheta_cosPhi_type.w);
        float3 _303;
        float _304;
        if (_244 == 3)
        {
            _303 = -LightingUniforms.lighting.lights[_222].direction.xyz;
            _304 = 1.0;
        }
        else
        {
            float3 _250 = LightingUniforms.lighting.lights[_222].position.xyz - in.in_var_TEXCOORD5.xyz;
            float _251 = length(_250);
            float3 _254 = _250 / float3(precise::max(_251, 9.9999996826552253889678874634872e-21));
            float _274;
            if (_251 > LightingUniforms.lighting.lights[_222].range_falloff_att0_att1.x)
            {
                _274 = 0.0;
            }
            else
            {
                float _267 = (LightingUniforms.lighting.lights[_222].range_falloff_att0_att1.z + (LightingUniforms.lighting.lights[_222].range_falloff_att0_att1.w * _251)) + ((LightingUniforms.lighting.lights[_222].att2_cosTheta_cosPhi_type.x * _251) * _251);
                float _273;
                if (_267 > 0.0)
                {
                    _273 = 1.0 / _267;
                }
                else
                {
                    _273 = 1.0;
                }
                _274 = _273;
            }
            float _300;
            if (_244 == 2)
            {
                float _280 = dot(-_254, LightingUniforms.lighting.lights[_222].direction.xyz);
                float _298;
                if (_280 > LightingUniforms.lighting.lights[_222].att2_cosTheta_cosPhi_type.y)
                {
                    _298 = 1.0;
                }
                else
                {
                    float _297;
                    if (_280 <= LightingUniforms.lighting.lights[_222].att2_cosTheta_cosPhi_type.z)
                    {
                        _297 = 0.0;
                    }
                    else
                    {
                        _297 = powr(fast::clamp((_280 - LightingUniforms.lighting.lights[_222].att2_cosTheta_cosPhi_type.z) / (LightingUniforms.lighting.lights[_222].att2_cosTheta_cosPhi_type.y - LightingUniforms.lighting.lights[_222].att2_cosTheta_cosPhi_type.z), 0.0, 1.0), LightingUniforms.lighting.lights[_222].range_falloff_att0_att1.y);
                    }
                    _298 = _297;
                }
                _300 = _274 * _298;
            }
            else
            {
                _300 = _274;
            }
            _303 = _254;
            _304 = _300;
        }
        _221 = _220 + (LightingUniforms.lighting.lights[_222].ambient.xyz * _304);
        float _307 = dot(_110, _303);
        if (_307 > 0.0)
        {
            float3 _347;
            if ((LightingUniforms.lighting.lightCount.y & 32) != 0)
            {
                float3 _326;
                if ((LightingUniforms.lighting.lightCount.y & 16) != 0)
                {
                    _326 = fast::normalize(-in.in_var_TEXCOORD5.xyz);
                }
                else
                {
                    _326 = float3(0.0, 0.0, -1.0);
                }
                float _329 = dot(_110, fast::normalize(_326 + _303));
                bool _336;
                if (_329 > 0.0)
                {
                    _336 = LightingUniforms.lighting.materialPower.x > 0.0;
                }
                else
                {
                    _336 = false;
                }
                float3 _346;
                if (_336)
                {
                    _346 = _215 + (LightingUniforms.lighting.lights[_222].specular.xyz * (powr(_329, LightingUniforms.lighting.materialPower.x) * _304));
                }
                else
                {
                    _346 = _215;
                }
                _347 = _346;
            }
            else
            {
                _347 = _215;
            }
            _216 = _347;
            _219 = _218 + (LightingUniforms.lighting.lights[_222].diffuse.xyz * (_307 * _304));
        }
        else
        {
            _216 = _215;
            _219 = _218;
        }
    }
    float4 _377 = texture0.sample(texture0Smplr, (in.in_var_TEXCOORD2.xy / float2((in.in_var_TEXCOORD2.w != 0.0) ? in.in_var_TEXCOORD2.w : 1.0)));
    float4 _378 = _377 * float4(fast::clamp(((_187.xyz * _220) + (_141.xyz * _218)) + _210.xyz, float3(0.0), float3(1.0)), fast::clamp(_141.w, 0.0, 1.0));
    float4 _385 = fast::clamp(float4((_378 * 2.0).xyz, _378.w), float4(0.0), float4(1.0));
    float4 _395;
    if (PixelUniforms.pixelFlags.y != 0)
    {
        float3 _393 = fast::clamp(_385.xyz + float4(fast::clamp(_164.xyz * _215, float3(0.0), float3(1.0)), 0.0).xyz, float3(0.0), float3(1.0));
        _395 = float4(_393.x, _393.y, _393.z, _385.w);
    }
    else
    {
        _395 = _385;
    }
    float _397 = fwidth(_395.w);
    float4 _449;
    if (PixelUniforms.coverage.x != 0)
    {
        float _444 = fast::clamp(((_395.w - (float(PixelUniforms.pixelFlags.w) * 0.0039215688593685626983642578125)) / precise::max(_397, 9.9999997473787516355514526367188e-05)) + 0.5, 0.0, 1.0);
        float4 _445 = _395;
        _445.w = _444;
        if (_444 <= 0.0)
        {
            discard_fragment();
        }
        _449 = _445;
    }
    else
    {
        bool _433;
        if (PixelUniforms.pixelFlags.z != 0)
        {
            int _415 = int(floor((fast::clamp(_395.w, 0.0, 1.0) * 255.0) + 0.5));
            bool _431;
            switch (PixelUniforms.pixelFlags.z)
            {
                case 1:
                {
                    _431 = false;
                    break;
                }
                case 2:
                {
                    _431 = _415 < PixelUniforms.pixelFlags.w;
                    break;
                }
                case 3:
                {
                    _431 = _415 == PixelUniforms.pixelFlags.w;
                    break;
                }
                case 4:
                {
                    _431 = _415 <= PixelUniforms.pixelFlags.w;
                    break;
                }
                case 5:
                {
                    _431 = _415 > PixelUniforms.pixelFlags.w;
                    break;
                }
                case 6:
                {
                    _431 = _415 != PixelUniforms.pixelFlags.w;
                    break;
                }
                case 7:
                {
                    _431 = _415 >= PixelUniforms.pixelFlags.w;
                    break;
                }
                default:
                {
                    _431 = true;
                    break;
                }
            }
            _433 = !_431;
        }
        else
        {
            _433 = false;
        }
        if (_433)
        {
            discard_fragment();
        }
        _449 = _395;
    }
    float _714;
    do
    {
        float4 _455 = float4(in.in_var_TEXCOORD5.xyz, 1.0);
        float _464 = dot(_455, PixelUniforms.shadowRows[2]);
        float3 _465 = float3(dot(_455, PixelUniforms.shadowRows[0]), dot(_455, PixelUniforms.shadowRows[1]), _464);
        float3 _474 = floor((_465 * ShadowUniforms.sliceScale.xyz) + ShadowUniforms.sliceOffset.xyz);
        float _475 = _474.x;
        bool _481;
        if ((isunordered(_475, 0.0) || _475 >= 0.0))
        {
            _481 = _474.y < 0.0;
        }
        else
        {
            _481 = true;
        }
        bool _487;
        if (!_481)
        {
            _487 = _474.z < 0.0;
        }
        else
        {
            _487 = true;
        }
        bool _492;
        if (!_487)
        {
            _492 = _475 > 23.0;
        }
        else
        {
            _492 = true;
        }
        bool _498;
        if (!_492)
        {
            _498 = _474.y > 23.0;
        }
        else
        {
            _498 = true;
        }
        bool _504;
        if (!_498)
        {
            _504 = _474.z > 23.0;
        }
        else
        {
            _504 = true;
        }
        if (_504)
        {
            _714 = 1.0;
            break;
        }
        int _507 = int(_475);
        int _511 = int(_474.y);
        int _515 = int(_474.z);
        int _525 = ((PixelUniforms.shadow.y & ShadowUniforms.slicesXY[_507].x) & ShadowUniforms.slicesXY[_511].z) & ShadowUniforms.slicesZ[_515].x;
        int _533 = ((PixelUniforms.shadow.z & ShadowUniforms.slicesXY[_507].y) & ShadowUniforms.slicesXY[_511].w) & ShadowUniforms.slicesZ[_515].y;
        float3 _534 = cross(_98, _99);
        float _535 = dot(_534, _534);
        float3 _543;
        if (_535 > 0.0)
        {
            _543 = _534 * (1.0 / sqrt(_535));
        }
        else
        {
            _543 = float3(0.0);
        }
        float3 _549;
        if (dot(_543, in.in_var_TEXCOORD5.xyz) > 0.0)
        {
            _549 = -_543;
        }
        else
        {
            _549 = _543;
        }
        float _551 = dot(_549, PixelUniforms.shadowRows[2].xyz);
        float _560 = ((_464 - ShadowUniforms.sun.y) * ShadowUniforms.sun.z) - ShadowUniforms.sun.w;
        float _562;
        _562 = 1.0;
        float _563;
        int _566;
        int _568;
        int _565 = _533;
        int _567 = _525;
        for (;;)
        {
            bool _575;
            if (_567 == 0)
            {
                _575 = _565 != 0;
            }
            else
            {
                _575 = true;
            }
            if (_575)
            {
                int _592;
                if (_567 != 0)
                {
                    _566 = _565;
                    _568 = _567 & (_567 - 1);
                    _592 = int(spvFindLSB(uint(_567)));
                }
                else
                {
                    _566 = _565 & (_565 - 1);
                    _568 = _567;
                    _592 = 32 + int(spvFindLSB(uint(_565)));
                }
                float2 _601 = (_465.xy * ShadowUniforms.casterMap[_592].xy) + ShadowUniforms.casterMap[_592].zw;
                float _602 = _601.x;
                bool _610;
                if ((isunordered(_602, ShadowUniforms.casterTile[_592].x) || _602 >= ShadowUniforms.casterTile[_592].x))
                {
                    _610 = _601.y < ShadowUniforms.casterTile[_592].y;
                }
                else
                {
                    _610 = true;
                }
                bool _616;
                if (!_610)
                {
                    _616 = _602 > ShadowUniforms.casterTile[_592].z;
                }
                else
                {
                    _616 = true;
                }
                bool _623;
                if (!_616)
                {
                    _623 = _601.y > ShadowUniforms.casterTile[_592].w;
                }
                else
                {
                    _623 = true;
                }
                if (_623)
                {
                    _563 = _562;
                    _562 = _563;
                    _565 = _566;
                    _567 = _568;
                    continue;
                }
                float _631 = (_464 - ShadowUniforms.casterFade[_592].x) * ShadowUniforms.casterFade[_592].y;
                bool _636;
                if ((isunordered(_631, 0.0) || _631 >= 0.0))
                {
                    _636 = _631 > 1.0;
                }
                else
                {
                    _636 = true;
                }
                if (_636)
                {
                    _563 = _562;
                    _562 = _563;
                    _565 = _566;
                    _567 = _568;
                    continue;
                }
                float _647 = (ShadowUniforms.casterFade[_592].z * (1.0 - _631)) * fast::clamp(((ShadowUniforms.casterFade[_592].w - _551) * 10.0) + 0.5, 0.0, 1.0);
                if ((1.0 - _647) >= _562)
                {
                    _563 = _562;
                    _562 = _563;
                    _565 = _566;
                    _567 = _568;
                    continue;
                }
                float2 _652 = floor(_601);
                float2 _653 = _601 - _652;
                float _655;
                _655 = 0.0;
                float _656;
                for (int _658 = 0; _658 < 4; _655 = _656, _658++)
                {
                    _656 = _655;
                    float _664;
                    for (int _666 = 0; _666 < 4; _656 = _664, _666++)
                    {
                        float _709;
                        if (texture3.read(uint2(int3(int2(_652 + float2(float(_666 - 1), float(_658 - 1))), 0).xy), 0).x < _560)
                        {
                            float _690 = _653.x;
                            float _698;
                            if (_666 == 0)
                            {
                                _698 = 1.0 - _690;
                            }
                            else
                            {
                                _698 = (_666 == 3) ? _690 : 1.0;
                            }
                            float _699 = _653.y;
                            float _707;
                            if (_658 == 0)
                            {
                                _707 = 1.0 - _699;
                            }
                            else
                            {
                                _707 = (_658 == 3) ? _699 : 1.0;
                            }
                            _709 = _698 * _707;
                        }
                        else
                        {
                            _709 = 0.0;
                        }
                        _664 = _656 + _709;
                    }
                }
                _563 = precise::min(_562, 1.0 - (_647 * (_655 * 0.111111111938953399658203125)));
                _562 = _563;
                _565 = _566;
                _567 = _568;
                continue;
            }
            else
            {
                break;
            }
        }
        _714 = _562;
        break;
    } while(false);
    float3 _716 = _449.xyz * _714;
    float4 _733;
    if (PixelUniforms.pixelFlags.x != 0)
    {
        float3 _731 = mix(PixelUniforms.fogColor.xyz, _716.xyz, float3(fast::clamp(in.in_var_TEXCOORD1.w, 0.0, 1.0)));
        _733 = float4(_731.x, _731.y, _731.z, _449.w);
    }
    else
    {
        _733 = float4(_716.x, _716.y, _716.z, _449.w);
    }
    out.out_var_SV_Target = _733;
    return out;
}

