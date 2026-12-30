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

fragment PSMain_out PSMain(PSMain_in in [[stage_in]], constant type_PixelUniforms& PixelUniforms [[buffer(0)]], constant type_LightingUniforms& LightingUniforms [[buffer(1)]], texture2d<float> texture0 [[texture(0)]], sampler texture0Smplr [[sampler(0)]])
{
    PSMain_out out = {};
    float3 _91;
    if (dot(in.in_var_TEXCOORD6.xyz, in.in_var_TEXCOORD6.xyz) > 0.0)
    {
        _91 = fast::normalize(in.in_var_TEXCOORD6.xyz) * in.in_var_TEXCOORD6.w;
    }
    else
    {
        _91 = float3(0.0);
    }
    float4 _98 = float4(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD5.w);
    float4 _123;
    do
    {
        bool _112;
        if (LightingUniforms.lighting.materialSource.x == 1)
        {
            _112 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
        }
        else
        {
            _112 = false;
        }
        if (_112)
        {
            _123 = in.in_var_TEXCOORD0;
            break;
        }
        bool _120;
        if (LightingUniforms.lighting.materialSource.x == 2)
        {
            _120 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
        }
        else
        {
            _120 = false;
        }
        if (_120)
        {
            _123 = _98;
            break;
        }
        _123 = LightingUniforms.lighting.materialDiffuse;
        break;
    } while(false);
    float4 _146;
    do
    {
        bool _135;
        if (LightingUniforms.lighting.materialSource.y == 1)
        {
            _135 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
        }
        else
        {
            _135 = false;
        }
        if (_135)
        {
            _146 = in.in_var_TEXCOORD0;
            break;
        }
        bool _143;
        if (LightingUniforms.lighting.materialSource.y == 2)
        {
            _143 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
        }
        else
        {
            _143 = false;
        }
        if (_143)
        {
            _146 = _98;
            break;
        }
        _146 = LightingUniforms.lighting.materialSpecular;
        break;
    } while(false);
    float4 _169;
    do
    {
        bool _158;
        if (LightingUniforms.lighting.materialSource.z == 1)
        {
            _158 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
        }
        else
        {
            _158 = false;
        }
        if (_158)
        {
            _169 = in.in_var_TEXCOORD0;
            break;
        }
        bool _166;
        if (LightingUniforms.lighting.materialSource.z == 2)
        {
            _166 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
        }
        else
        {
            _166 = false;
        }
        if (_166)
        {
            _169 = _98;
            break;
        }
        _169 = LightingUniforms.lighting.materialAmbient;
        break;
    } while(false);
    float4 _192;
    do
    {
        bool _181;
        if (LightingUniforms.lighting.materialSource.w == 1)
        {
            _181 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
        }
        else
        {
            _181 = false;
        }
        if (_181)
        {
            _192 = in.in_var_TEXCOORD0;
            break;
        }
        bool _189;
        if (LightingUniforms.lighting.materialSource.w == 2)
        {
            _189 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
        }
        else
        {
            _189 = false;
        }
        if (_189)
        {
            _192 = _98;
            break;
        }
        _192 = LightingUniforms.lighting.materialEmissive;
        break;
    } while(false);
    float3 _197;
    float3 _200;
    float3 _202;
    _197 = float3(0.0);
    _200 = float3(0.0);
    _202 = LightingUniforms.lighting.globalAmbient.xyz;
    float3 _203;
    float3 _198;
    float3 _201;
    for (int _204 = 0; _204 < LightingUniforms.lighting.lightCount.x; _197 = _198, _200 = _201, _202 = _203, _204++)
    {
        int _226 = int(LightingUniforms.lighting.lights[_204].att2_cosTheta_cosPhi_type.w);
        float3 _285;
        float _286;
        if (_226 == 3)
        {
            _285 = -LightingUniforms.lighting.lights[_204].direction.xyz;
            _286 = 1.0;
        }
        else
        {
            float3 _232 = LightingUniforms.lighting.lights[_204].position.xyz - in.in_var_TEXCOORD5.xyz;
            float _233 = length(_232);
            float3 _236 = _232 / float3(precise::max(_233, 9.9999996826552253889678874634872e-21));
            float _256;
            if (_233 > LightingUniforms.lighting.lights[_204].range_falloff_att0_att1.x)
            {
                _256 = 0.0;
            }
            else
            {
                float _249 = (LightingUniforms.lighting.lights[_204].range_falloff_att0_att1.z + (LightingUniforms.lighting.lights[_204].range_falloff_att0_att1.w * _233)) + ((LightingUniforms.lighting.lights[_204].att2_cosTheta_cosPhi_type.x * _233) * _233);
                float _255;
                if (_249 > 0.0)
                {
                    _255 = 1.0 / _249;
                }
                else
                {
                    _255 = 1.0;
                }
                _256 = _255;
            }
            float _282;
            if (_226 == 2)
            {
                float _262 = dot(-_236, LightingUniforms.lighting.lights[_204].direction.xyz);
                float _280;
                if (_262 > LightingUniforms.lighting.lights[_204].att2_cosTheta_cosPhi_type.y)
                {
                    _280 = 1.0;
                }
                else
                {
                    float _279;
                    if (_262 <= LightingUniforms.lighting.lights[_204].att2_cosTheta_cosPhi_type.z)
                    {
                        _279 = 0.0;
                    }
                    else
                    {
                        _279 = powr(fast::clamp((_262 - LightingUniforms.lighting.lights[_204].att2_cosTheta_cosPhi_type.z) / (LightingUniforms.lighting.lights[_204].att2_cosTheta_cosPhi_type.y - LightingUniforms.lighting.lights[_204].att2_cosTheta_cosPhi_type.z), 0.0, 1.0), LightingUniforms.lighting.lights[_204].range_falloff_att0_att1.y);
                    }
                    _280 = _279;
                }
                _282 = _256 * _280;
            }
            else
            {
                _282 = _256;
            }
            _285 = _236;
            _286 = _282;
        }
        _203 = _202 + (LightingUniforms.lighting.lights[_204].ambient.xyz * _286);
        float _289 = dot(_91, _285);
        if (_289 > 0.0)
        {
            float3 _329;
            if ((LightingUniforms.lighting.lightCount.y & 32) != 0)
            {
                float3 _308;
                if ((LightingUniforms.lighting.lightCount.y & 16) != 0)
                {
                    _308 = fast::normalize(-in.in_var_TEXCOORD5.xyz);
                }
                else
                {
                    _308 = float3(0.0, 0.0, -1.0);
                }
                float _311 = dot(_91, fast::normalize(_308 + _285));
                bool _318;
                if (_311 > 0.0)
                {
                    _318 = LightingUniforms.lighting.materialPower.x > 0.0;
                }
                else
                {
                    _318 = false;
                }
                float3 _328;
                if (_318)
                {
                    _328 = _197 + (LightingUniforms.lighting.lights[_204].specular.xyz * (powr(_311, LightingUniforms.lighting.materialPower.x) * _286));
                }
                else
                {
                    _328 = _197;
                }
                _329 = _328;
            }
            else
            {
                _329 = _197;
            }
            _198 = _329;
            _201 = _200 + (LightingUniforms.lighting.lights[_204].diffuse.xyz * (_289 * _286));
        }
        else
        {
            _198 = _197;
            _201 = _200;
        }
    }
    float4 _359 = texture0.sample(texture0Smplr, (in.in_var_TEXCOORD2.xy / float2((in.in_var_TEXCOORD2.w != 0.0) ? in.in_var_TEXCOORD2.w : 1.0)));
    float4 _360 = _359 * float4(fast::clamp(((_169.xyz * _202) + (_123.xyz * _200)) + _192.xyz, float3(0.0), float3(1.0)), fast::clamp(_123.w, 0.0, 1.0));
    float4 _367 = fast::clamp(float4((_360 * 2.0).xyz, _360.w), float4(0.0), float4(1.0));
    float4 _377;
    if (PixelUniforms.pixelFlags.y != 0)
    {
        float3 _375 = fast::clamp(_367.xyz + float4(fast::clamp(_146.xyz * _197, float3(0.0), float3(1.0)), 0.0).xyz, float3(0.0), float3(1.0));
        _377 = float4(_375.x, _375.y, _375.z, _367.w);
    }
    else
    {
        _377 = _367;
    }
    float _379 = fwidth(_377.w);
    float4 _431;
    if (PixelUniforms.coverage.x != 0)
    {
        float _426 = fast::clamp(((_377.w - (float(PixelUniforms.pixelFlags.w) * 0.0039215688593685626983642578125)) / precise::max(_379, 9.9999997473787516355514526367188e-05)) + 0.5, 0.0, 1.0);
        float4 _427 = _377;
        _427.w = _426;
        if (_426 <= 0.0)
        {
            discard_fragment();
        }
        _431 = _427;
    }
    else
    {
        bool _415;
        if (PixelUniforms.pixelFlags.z != 0)
        {
            int _397 = int(floor((fast::clamp(_377.w, 0.0, 1.0) * 255.0) + 0.5));
            bool _413;
            switch (PixelUniforms.pixelFlags.z)
            {
                case 1:
                {
                    _413 = false;
                    break;
                }
                case 2:
                {
                    _413 = _397 < PixelUniforms.pixelFlags.w;
                    break;
                }
                case 3:
                {
                    _413 = _397 == PixelUniforms.pixelFlags.w;
                    break;
                }
                case 4:
                {
                    _413 = _397 <= PixelUniforms.pixelFlags.w;
                    break;
                }
                case 5:
                {
                    _413 = _397 > PixelUniforms.pixelFlags.w;
                    break;
                }
                case 6:
                {
                    _413 = _397 != PixelUniforms.pixelFlags.w;
                    break;
                }
                case 7:
                {
                    _413 = _397 >= PixelUniforms.pixelFlags.w;
                    break;
                }
                default:
                {
                    _413 = true;
                    break;
                }
            }
            _415 = !_413;
        }
        else
        {
            _415 = false;
        }
        if (_415)
        {
            discard_fragment();
        }
        _431 = _377;
    }
    float4 _447;
    if (PixelUniforms.pixelFlags.x != 0)
    {
        float3 _445 = mix(PixelUniforms.fogColor.xyz, _431.xyz, float3(fast::clamp(in.in_var_TEXCOORD1.w, 0.0, 1.0)));
        _447 = float4(_445.x, _445.y, _445.z, _431.w);
    }
    else
    {
        _447 = _431;
    }
    out.out_var_SV_Target = _447;
    return out;
}

