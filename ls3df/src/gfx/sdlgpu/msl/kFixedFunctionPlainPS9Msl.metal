#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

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

fragment PSMain_out PSMain(PSMain_in in [[stage_in]], constant type_PixelUniforms& PixelUniforms [[buffer(0)]], constant type_LightingUniforms& LightingUniforms [[buffer(1)]], texture2d<float> texture0 [[texture(0)]], texture2d<float> texture5 [[texture(5)]], texture2d<float> texture6 [[texture(6)]], sampler texture0Smplr [[sampler(0)]], sampler texture5Smplr [[sampler(5)]], sampler texture6Smplr [[sampler(6)]])
{
    PSMain_out out = {};
    float3 _88 = dfdx(in.in_var_TEXCOORD5.xyz);
    float3 _89 = dfdy(in.in_var_TEXCOORD5.xyz);
    float3 _100;
    if (dot(in.in_var_TEXCOORD6.xyz, in.in_var_TEXCOORD6.xyz) > 0.0)
    {
        _100 = fast::normalize(in.in_var_TEXCOORD6.xyz) * in.in_var_TEXCOORD6.w;
    }
    else
    {
        _100 = float3(0.0);
    }
    float2 _107 = in.in_var_TEXCOORD2.xy / float2((in.in_var_TEXCOORD2.w != 0.0) ? in.in_var_TEXCOORD2.w : 1.0);
    bool _115;
    if (PixelUniforms.surfaceMaps.x != 0)
    {
        _115 = dot(_100, _100) > 0.0;
    }
    else
    {
        _115 = false;
    }
    float3 _170;
    if (_115)
    {
        float3 _118 = fast::normalize(in.in_var_TEXCOORD6.xyz);
        float3 _166;
        do
        {
            float2 _121 = dfdx(_107);
            float2 _122 = dfdy(_107);
            float4 _124 = texture5.sample(texture5Smplr, _107);
            float2 _127 = (_124.xy * 2.0) - float2(1.0);
            float3 _128 = cross(_89, _118);
            float3 _129 = cross(_118, _88);
            float _132 = (dot(_88, _128) < 0.0) ? (-1.0) : 1.0;
            float3 _138 = ((_128 * _121.x) + (_129 * _122.x)) * _132;
            float3 _144 = ((_128 * _121.y) + (_129 * _122.y)) * _132;
            float _147 = precise::max(dot(_138, _138), dot(_144, _144));
            if (_147 <= 0.0)
            {
                _166 = _118;
                break;
            }
            _166 = fast::normalize((((_138 * _127.x) + (_144 * _127.y)) * (1.0 / sqrt(_147))) + (_118 * sqrt(fast::clamp(1.0 - dot(_127, _127), 0.0, 1.0))));
            break;
        } while(false);
        _170 = _166 * in.in_var_TEXCOORD6.w;
    }
    else
    {
        _170 = _100;
    }
    float4 _193;
    if (PixelUniforms.surfaceMaps.y != 0)
    {
        float4 _177 = texture6.sample(texture6Smplr, _107);
        float4 _192;
        if (PixelUniforms.surfaceMaps.y == 2)
        {
            float4 _191 = _177;
            _191.w = exp2(1.0 + (10.0 * _177.w));
            _192 = _191;
        }
        else
        {
            float4 _186 = _177;
            _186.w = (LightingUniforms.lighting.materialPower.x > 1.0) ? LightingUniforms.lighting.materialPower.x : 32.0;
            _192 = _186;
        }
        _193 = _192;
    }
    else
    {
        _193 = float4(0.0);
    }
    float4 _199 = float4(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD5.w);
    float4 _224;
    do
    {
        bool _213;
        if (LightingUniforms.lighting.materialSource.x == 1)
        {
            _213 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
        }
        else
        {
            _213 = false;
        }
        if (_213)
        {
            _224 = in.in_var_TEXCOORD0;
            break;
        }
        bool _221;
        if (LightingUniforms.lighting.materialSource.x == 2)
        {
            _221 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
        }
        else
        {
            _221 = false;
        }
        if (_221)
        {
            _224 = _199;
            break;
        }
        _224 = LightingUniforms.lighting.materialDiffuse;
        break;
    } while(false);
    float4 _247;
    do
    {
        bool _236;
        if (LightingUniforms.lighting.materialSource.y == 1)
        {
            _236 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
        }
        else
        {
            _236 = false;
        }
        if (_236)
        {
            _247 = in.in_var_TEXCOORD0;
            break;
        }
        bool _244;
        if (LightingUniforms.lighting.materialSource.y == 2)
        {
            _244 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
        }
        else
        {
            _244 = false;
        }
        if (_244)
        {
            _247 = _199;
            break;
        }
        _247 = LightingUniforms.lighting.materialSpecular;
        break;
    } while(false);
    float4 _270;
    do
    {
        bool _259;
        if (LightingUniforms.lighting.materialSource.z == 1)
        {
            _259 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
        }
        else
        {
            _259 = false;
        }
        if (_259)
        {
            _270 = in.in_var_TEXCOORD0;
            break;
        }
        bool _267;
        if (LightingUniforms.lighting.materialSource.z == 2)
        {
            _267 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
        }
        else
        {
            _267 = false;
        }
        if (_267)
        {
            _270 = _199;
            break;
        }
        _270 = LightingUniforms.lighting.materialAmbient;
        break;
    } while(false);
    float4 _293;
    do
    {
        bool _282;
        if (LightingUniforms.lighting.materialSource.w == 1)
        {
            _282 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
        }
        else
        {
            _282 = false;
        }
        if (_282)
        {
            _293 = in.in_var_TEXCOORD0;
            break;
        }
        bool _290;
        if (LightingUniforms.lighting.materialSource.w == 2)
        {
            _290 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
        }
        else
        {
            _290 = false;
        }
        if (_290)
        {
            _293 = _199;
            break;
        }
        _293 = LightingUniforms.lighting.materialEmissive;
        break;
    } while(false);
    float3 _298;
    float3 _301;
    float3 _303;
    _298 = float3(0.0);
    _301 = float3(0.0);
    _303 = LightingUniforms.lighting.globalAmbient.xyz;
    float3 _304;
    float3 _299;
    float3 _302;
    for (int _305 = 0; _305 < LightingUniforms.lighting.lightCount.x; _298 = _299, _301 = _302, _303 = _304, _305++)
    {
        int _327 = int(LightingUniforms.lighting.lights[_305].att2_cosTheta_cosPhi_type.w);
        float3 _386;
        float _387;
        if (_327 == 3)
        {
            _386 = -LightingUniforms.lighting.lights[_305].direction.xyz;
            _387 = 1.0;
        }
        else
        {
            float3 _333 = LightingUniforms.lighting.lights[_305].position.xyz - in.in_var_TEXCOORD5.xyz;
            float _334 = length(_333);
            float3 _337 = _333 / float3(precise::max(_334, 9.9999996826552253889678874634872e-21));
            float _357;
            if (_334 > LightingUniforms.lighting.lights[_305].range_falloff_att0_att1.x)
            {
                _357 = 0.0;
            }
            else
            {
                float _350 = (LightingUniforms.lighting.lights[_305].range_falloff_att0_att1.z + (LightingUniforms.lighting.lights[_305].range_falloff_att0_att1.w * _334)) + ((LightingUniforms.lighting.lights[_305].att2_cosTheta_cosPhi_type.x * _334) * _334);
                float _356;
                if (_350 > 0.0)
                {
                    _356 = 1.0 / _350;
                }
                else
                {
                    _356 = 1.0;
                }
                _357 = _356;
            }
            float _383;
            if (_327 == 2)
            {
                float _363 = dot(-_337, LightingUniforms.lighting.lights[_305].direction.xyz);
                float _381;
                if (_363 > LightingUniforms.lighting.lights[_305].att2_cosTheta_cosPhi_type.y)
                {
                    _381 = 1.0;
                }
                else
                {
                    float _380;
                    if (_363 <= LightingUniforms.lighting.lights[_305].att2_cosTheta_cosPhi_type.z)
                    {
                        _380 = 0.0;
                    }
                    else
                    {
                        _380 = powr(fast::clamp((_363 - LightingUniforms.lighting.lights[_305].att2_cosTheta_cosPhi_type.z) / (LightingUniforms.lighting.lights[_305].att2_cosTheta_cosPhi_type.y - LightingUniforms.lighting.lights[_305].att2_cosTheta_cosPhi_type.z), 0.0, 1.0), LightingUniforms.lighting.lights[_305].range_falloff_att0_att1.y);
                    }
                    _381 = _380;
                }
                _383 = _357 * _381;
            }
            else
            {
                _383 = _357;
            }
            _386 = _337;
            _387 = _383;
        }
        _304 = _303 + (LightingUniforms.lighting.lights[_305].ambient.xyz * _387);
        float _390 = dot(_170, _386);
        if (_390 > 0.0)
        {
            float3 _450;
            if (_193.w > 0.0)
            {
                float _441 = dot(fast::normalize(_170), fast::normalize(fast::normalize(-in.in_var_TEXCOORD5.xyz) + _386));
                float3 _449;
                if (_441 > 0.0)
                {
                    _449 = _298 + (LightingUniforms.lighting.lights[_305].diffuse.xyz * (powr(_441, _193.w) * _387));
                }
                else
                {
                    _449 = _298;
                }
                _450 = _449;
            }
            else
            {
                float3 _435;
                if ((LightingUniforms.lighting.lightCount.y & 32) != 0)
                {
                    float3 _414;
                    if ((LightingUniforms.lighting.lightCount.y & 16) != 0)
                    {
                        _414 = fast::normalize(-in.in_var_TEXCOORD5.xyz);
                    }
                    else
                    {
                        _414 = float3(0.0, 0.0, -1.0);
                    }
                    float _417 = dot(_170, fast::normalize(_414 + _386));
                    bool _424;
                    if (_417 > 0.0)
                    {
                        _424 = LightingUniforms.lighting.materialPower.x > 0.0;
                    }
                    else
                    {
                        _424 = false;
                    }
                    float3 _434;
                    if (_424)
                    {
                        _434 = _298 + (LightingUniforms.lighting.lights[_305].specular.xyz * (powr(_417, LightingUniforms.lighting.materialPower.x) * _387));
                    }
                    else
                    {
                        _434 = _298;
                    }
                    _435 = _434;
                }
                else
                {
                    _435 = _298;
                }
                _450 = _435;
            }
            _299 = _450;
            _302 = _301 + (LightingUniforms.lighting.lights[_305].diffuse.xyz * (_390 * _387));
        }
        else
        {
            _299 = _298;
            _302 = _301;
        }
    }
    float4 _492;
    if (_193.w > 0.0)
    {
        _492 = float4(fast::clamp((_193.xyz * _298) * (2.0 * fast::clamp(precise::max(_224.x, precise::max(_224.y, _224.z)), 0.0, 1.0)), float3(0.0), float3(1.0)), 0.0);
    }
    else
    {
        _492 = float4(fast::clamp(_247.xyz * _298, float3(0.0), float3(1.0)), 0.0);
    }
    float4 _500 = texture0.sample(texture0Smplr, (in.in_var_TEXCOORD2.xy / float2((in.in_var_TEXCOORD2.w != 0.0) ? in.in_var_TEXCOORD2.w : 1.0)));
    float4 _501 = _500 * float4(fast::clamp(((_270.xyz * _303) + (_224.xyz * _301)) + _293.xyz, float3(0.0), float3(1.0)), fast::clamp(_224.w, 0.0, 1.0));
    float4 _508 = fast::clamp(float4((_501 * 2.0).xyz, _501.w), float4(0.0), float4(1.0));
    float4 _518;
    if (PixelUniforms.pixelFlags.y != 0)
    {
        float3 _516 = fast::clamp(_508.xyz + _492.xyz, float3(0.0), float3(1.0));
        _518 = float4(_516.x, _516.y, _516.z, _508.w);
    }
    else
    {
        _518 = _508;
    }
    float _520 = fwidth(_518.w);
    float4 _572;
    if (PixelUniforms.coverage.x != 0)
    {
        float _567 = fast::clamp(((_518.w - (float(PixelUniforms.pixelFlags.w) * 0.0039215688593685626983642578125)) / precise::max(_520, 9.9999997473787516355514526367188e-05)) + 0.5, 0.0, 1.0);
        float4 _568 = _518;
        _568.w = _567;
        if (_567 <= 0.0)
        {
            discard_fragment();
        }
        _572 = _568;
    }
    else
    {
        bool _556;
        if (PixelUniforms.pixelFlags.z != 0)
        {
            int _538 = int(floor((fast::clamp(_518.w, 0.0, 1.0) * 255.0) + 0.5));
            bool _554;
            switch (PixelUniforms.pixelFlags.z)
            {
                case 1:
                {
                    _554 = false;
                    break;
                }
                case 2:
                {
                    _554 = _538 < PixelUniforms.pixelFlags.w;
                    break;
                }
                case 3:
                {
                    _554 = _538 == PixelUniforms.pixelFlags.w;
                    break;
                }
                case 4:
                {
                    _554 = _538 <= PixelUniforms.pixelFlags.w;
                    break;
                }
                case 5:
                {
                    _554 = _538 > PixelUniforms.pixelFlags.w;
                    break;
                }
                case 6:
                {
                    _554 = _538 != PixelUniforms.pixelFlags.w;
                    break;
                }
                case 7:
                {
                    _554 = _538 >= PixelUniforms.pixelFlags.w;
                    break;
                }
                default:
                {
                    _554 = true;
                    break;
                }
            }
            _556 = !_554;
        }
        else
        {
            _556 = false;
        }
        if (_556)
        {
            discard_fragment();
        }
        _572 = _518;
    }
    float4 _588;
    if (PixelUniforms.pixelFlags.x != 0)
    {
        float3 _586 = mix(PixelUniforms.fogColor.xyz, _572.xyz, float3(fast::clamp(in.in_var_TEXCOORD1.w, 0.0, 1.0)));
        _588 = float4(_586.x, _586.y, _586.z, _572.w);
    }
    else
    {
        _588 = _572;
    }
    out.out_var_SV_Target = _588;
    return out;
}

