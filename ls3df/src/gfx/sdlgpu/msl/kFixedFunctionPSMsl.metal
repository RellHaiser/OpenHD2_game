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

constant float _145 = {};
constant float _147 = {};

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

fragment PSMain_out PSMain(PSMain_in in [[stage_in]], constant type_PixelUniforms& PixelUniforms [[buffer(0)]], constant type_LightingUniforms& LightingUniforms [[buffer(1)]], constant type_ShadowUniforms& ShadowUniforms [[buffer(2)]], texture2d<float> texture0 [[texture(0)]], texture2d<float> texture1 [[texture(1)]], texture2d<float> texture2 [[texture(2)]], texture2d<float> texture3 [[texture(3)]], texture2d<float> texture4 [[texture(4)]], texture2d<float> texture5 [[texture(5)]], texture2d<float> texture6 [[texture(6)]], texture2d<float> texture7 [[texture(7)]], sampler texture0Smplr [[sampler(0)]], sampler texture1Smplr [[sampler(1)]], sampler texture2Smplr [[sampler(2)]], sampler texture3Smplr [[sampler(3)]], sampler texture4Smplr [[sampler(4)]], sampler texture5Smplr [[sampler(5)]], sampler texture6Smplr [[sampler(6)]], sampler texture7Smplr [[sampler(7)]], float4 gl_FragCoord [[position]])
{
    PSMain_out out = {};
    float3 _160 = dfdx(in.in_var_TEXCOORD5.xyz);
    float3 _161 = dfdy(in.in_var_TEXCOORD5.xyz);
    float _674;
    float4 _675;
    float4 _676;
    float3 _677;
    if (PixelUniforms.coverage.w != 0)
    {
        float3 _178;
        if (dot(in.in_var_TEXCOORD6.xyz, in.in_var_TEXCOORD6.xyz) > 0.0)
        {
            _178 = fast::normalize(in.in_var_TEXCOORD6.xyz) * in.in_var_TEXCOORD6.w;
        }
        else
        {
            _178 = float3(0.0);
        }
        float4 _370;
        float _371;
        float4 _372;
        float3 _373;
        if ((PixelUniforms.surfaceMaps.x | PixelUniforms.surfaceMaps.y) != 0)
        {
            bool _189 = PixelUniforms.surfaceMaps.z != 0;
            float2 _207;
            if (_189)
            {
                _207 = in.in_var_TEXCOORD3.xy / float2((in.in_var_TEXCOORD3.w != 0.0) ? in.in_var_TEXCOORD3.w : 1.0);
            }
            else
            {
                _207 = in.in_var_TEXCOORD2.xy / float2((in.in_var_TEXCOORD2.w != 0.0) ? in.in_var_TEXCOORD2.w : 1.0);
            }
            bool _213;
            if (PixelUniforms.surfaceMaps.x != 0)
            {
                _213 = dot(_178, _178) > 0.0;
            }
            else
            {
                _213 = false;
            }
            float3 _268;
            if (_213)
            {
                float3 _216 = fast::normalize(in.in_var_TEXCOORD6.xyz);
                float3 _264;
                do
                {
                    float2 _219 = dfdx(_207);
                    float2 _220 = dfdy(_207);
                    float4 _222 = texture5.sample(texture5Smplr, _207);
                    float2 _225 = (_222.xy * 2.0) - float2(1.0);
                    float3 _226 = cross(_161, _216);
                    float3 _227 = cross(_216, _160);
                    float _230 = (dot(_160, _226) < 0.0) ? (-1.0) : 1.0;
                    float3 _236 = ((_226 * _219.x) + (_227 * _220.x)) * _230;
                    float3 _242 = ((_226 * _219.y) + (_227 * _220.y)) * _230;
                    float _245 = precise::max(dot(_236, _236), dot(_242, _242));
                    if (_245 <= 0.0)
                    {
                        _264 = _216;
                        break;
                    }
                    _264 = fast::normalize((((_236 * _225.x) + (_242 * _225.y)) * (1.0 / sqrt(_245))) + (_216 * sqrt(fast::clamp(1.0 - dot(_225, _225), 0.0, 1.0))));
                    break;
                } while(false);
                _268 = _264 * in.in_var_TEXCOORD6.w;
            }
            else
            {
                _268 = _178;
            }
            float4 _289;
            if (PixelUniforms.surfaceMaps.y != 0)
            {
                float4 _273 = texture6.sample(texture6Smplr, _207);
                float4 _288;
                if (PixelUniforms.surfaceMaps.y == 2)
                {
                    float4 _287 = _273;
                    _287.w = exp2(1.0 + (10.0 * _273.w));
                    _288 = _287;
                }
                else
                {
                    float4 _282 = _273;
                    _282.w = (LightingUniforms.lighting.materialPower.x > 1.0) ? LightingUniforms.lighting.materialPower.x : 32.0;
                    _288 = _282;
                }
                _289 = _288;
            }
            else
            {
                _289 = float4(0.0);
            }
            bool _294;
            if (_189)
            {
                _294 = dot(_268, _268) > 0.0;
            }
            else
            {
                _294 = false;
            }
            float _368;
            float4 _369;
            if (_294)
            {
                float4 _305 = texture7.sample(texture7Smplr, (in.in_var_TEXCOORD2.xy / float2((in.in_var_TEXCOORD2.w != 0.0) ? in.in_var_TEXCOORD2.w : 1.0)));
                float3 _309 = ((_305.xyz * 255.0) - float3(128.0)) * float3(0.0078740157186985015869140625);
                float3 _323 = float3(dot(_309, PixelUniforms.lightX.xyz), dot(_309, PixelUniforms.lightY.xyz), dot(_309, cross(PixelUniforms.lightX.xyz, PixelUniforms.lightY.xyz)) * PixelUniforms.lightX.w);
                float _325 = precise::min(length(_323), 1.0);
                float _366;
                float4 _367;
                if (_325 > 0.00999999977648258209228515625)
                {
                    float3 _329 = fast::normalize(_323);
                    float3 _330 = fast::normalize(_268);
                    float _332 = dot(fast::normalize(in.in_var_TEXCOORD6.xyz), _329);
                    float _333 = precise::max(_332, 0.20000000298023223876953125);
                    float _334 = dot(_330, _329);
                    float _346 = dot(_330, fast::normalize(fast::normalize(-in.in_var_TEXCOORD5.xyz) + _329));
                    bool _352;
                    if (_289.w > 0.0)
                    {
                        _352 = _334 > 0.0;
                    }
                    else
                    {
                        _352 = false;
                    }
                    bool _356;
                    if (_352)
                    {
                        _356 = _346 > 0.0;
                    }
                    else
                    {
                        _356 = false;
                    }
                    float4 _365;
                    if (_356)
                    {
                        float3 _363 = _289.xyz * ((powr(_346, _289.w) * _325) / _333);
                        _365 = float4(_363.x, _363.y, _363.z, float4(0.0).w);
                    }
                    else
                    {
                        _365 = float4(0.0);
                    }
                    _366 = fast::clamp(1.0 + ((_325 * (precise::max(_334, 0.0) - precise::max(_332, 0.0))) / _333), 0.0, 2.0);
                    _367 = _365;
                }
                else
                {
                    _366 = 1.0;
                    _367 = float4(0.0);
                }
                _368 = _366;
                _369 = _367;
            }
            else
            {
                _368 = 1.0;
                _369 = float4(0.0);
            }
            _370 = _289;
            _371 = _368;
            _372 = _369;
            _373 = _268;
        }
        else
        {
            _370 = float4(0.0);
            _371 = 1.0;
            _372 = float4(0.0);
            _373 = _178;
        }
        float4 _379 = float4(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD5.w);
        float4 _404;
        do
        {
            bool _393;
            if (LightingUniforms.lighting.materialSource.x == 1)
            {
                _393 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
            }
            else
            {
                _393 = false;
            }
            if (_393)
            {
                _404 = in.in_var_TEXCOORD0;
                break;
            }
            bool _401;
            if (LightingUniforms.lighting.materialSource.x == 2)
            {
                _401 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
            }
            else
            {
                _401 = false;
            }
            if (_401)
            {
                _404 = _379;
                break;
            }
            _404 = LightingUniforms.lighting.materialDiffuse;
            break;
        } while(false);
        float4 _427;
        do
        {
            bool _416;
            if (LightingUniforms.lighting.materialSource.y == 1)
            {
                _416 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
            }
            else
            {
                _416 = false;
            }
            if (_416)
            {
                _427 = in.in_var_TEXCOORD0;
                break;
            }
            bool _424;
            if (LightingUniforms.lighting.materialSource.y == 2)
            {
                _424 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
            }
            else
            {
                _424 = false;
            }
            if (_424)
            {
                _427 = _379;
                break;
            }
            _427 = LightingUniforms.lighting.materialSpecular;
            break;
        } while(false);
        float4 _450;
        do
        {
            bool _439;
            if (LightingUniforms.lighting.materialSource.z == 1)
            {
                _439 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
            }
            else
            {
                _439 = false;
            }
            if (_439)
            {
                _450 = in.in_var_TEXCOORD0;
                break;
            }
            bool _447;
            if (LightingUniforms.lighting.materialSource.z == 2)
            {
                _447 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
            }
            else
            {
                _447 = false;
            }
            if (_447)
            {
                _450 = _379;
                break;
            }
            _450 = LightingUniforms.lighting.materialAmbient;
            break;
        } while(false);
        float4 _473;
        do
        {
            bool _462;
            if (LightingUniforms.lighting.materialSource.w == 1)
            {
                _462 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
            }
            else
            {
                _462 = false;
            }
            if (_462)
            {
                _473 = in.in_var_TEXCOORD0;
                break;
            }
            bool _470;
            if (LightingUniforms.lighting.materialSource.w == 2)
            {
                _470 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
            }
            else
            {
                _470 = false;
            }
            if (_470)
            {
                _473 = _379;
                break;
            }
            _473 = LightingUniforms.lighting.materialEmissive;
            break;
        } while(false);
        float3 _478;
        float3 _481;
        float3 _483;
        _478 = float3(0.0);
        _481 = float3(0.0);
        _483 = LightingUniforms.lighting.globalAmbient.xyz;
        float3 _484;
        float3 _479;
        float3 _482;
        for (int _485 = 0; _485 < LightingUniforms.lighting.lightCount.x; _478 = _479, _481 = _482, _483 = _484, _485++)
        {
            int _507 = int(LightingUniforms.lighting.lights[_485].att2_cosTheta_cosPhi_type.w);
            float3 _566;
            float _567;
            if (_507 == 3)
            {
                _566 = -LightingUniforms.lighting.lights[_485].direction.xyz;
                _567 = 1.0;
            }
            else
            {
                float3 _513 = LightingUniforms.lighting.lights[_485].position.xyz - in.in_var_TEXCOORD5.xyz;
                float _514 = length(_513);
                float3 _517 = _513 / float3(precise::max(_514, 9.9999996826552253889678874634872e-21));
                float _537;
                if (_514 > LightingUniforms.lighting.lights[_485].range_falloff_att0_att1.x)
                {
                    _537 = 0.0;
                }
                else
                {
                    float _530 = (LightingUniforms.lighting.lights[_485].range_falloff_att0_att1.z + (LightingUniforms.lighting.lights[_485].range_falloff_att0_att1.w * _514)) + ((LightingUniforms.lighting.lights[_485].att2_cosTheta_cosPhi_type.x * _514) * _514);
                    float _536;
                    if (_530 > 0.0)
                    {
                        _536 = 1.0 / _530;
                    }
                    else
                    {
                        _536 = 1.0;
                    }
                    _537 = _536;
                }
                float _563;
                if (_507 == 2)
                {
                    float _543 = dot(-_517, LightingUniforms.lighting.lights[_485].direction.xyz);
                    float _561;
                    if (_543 > LightingUniforms.lighting.lights[_485].att2_cosTheta_cosPhi_type.y)
                    {
                        _561 = 1.0;
                    }
                    else
                    {
                        float _560;
                        if (_543 <= LightingUniforms.lighting.lights[_485].att2_cosTheta_cosPhi_type.z)
                        {
                            _560 = 0.0;
                        }
                        else
                        {
                            _560 = powr(fast::clamp((_543 - LightingUniforms.lighting.lights[_485].att2_cosTheta_cosPhi_type.z) / (LightingUniforms.lighting.lights[_485].att2_cosTheta_cosPhi_type.y - LightingUniforms.lighting.lights[_485].att2_cosTheta_cosPhi_type.z), 0.0, 1.0), LightingUniforms.lighting.lights[_485].range_falloff_att0_att1.y);
                        }
                        _561 = _560;
                    }
                    _563 = _537 * _561;
                }
                else
                {
                    _563 = _537;
                }
                _566 = _517;
                _567 = _563;
            }
            _484 = _483 + (LightingUniforms.lighting.lights[_485].ambient.xyz * _567);
            float _570 = dot(_373, _566);
            if (_570 > 0.0)
            {
                float3 _630;
                if (_370.w > 0.0)
                {
                    float _621 = dot(fast::normalize(_373), fast::normalize(fast::normalize(-in.in_var_TEXCOORD5.xyz) + _566));
                    float3 _629;
                    if (_621 > 0.0)
                    {
                        _629 = _478 + (LightingUniforms.lighting.lights[_485].diffuse.xyz * (powr(_621, _370.w) * _567));
                    }
                    else
                    {
                        _629 = _478;
                    }
                    _630 = _629;
                }
                else
                {
                    float3 _615;
                    if ((LightingUniforms.lighting.lightCount.y & 32) != 0)
                    {
                        float3 _594;
                        if ((LightingUniforms.lighting.lightCount.y & 16) != 0)
                        {
                            _594 = fast::normalize(-in.in_var_TEXCOORD5.xyz);
                        }
                        else
                        {
                            _594 = float3(0.0, 0.0, -1.0);
                        }
                        float _597 = dot(_373, fast::normalize(_594 + _566));
                        bool _604;
                        if (_597 > 0.0)
                        {
                            _604 = LightingUniforms.lighting.materialPower.x > 0.0;
                        }
                        else
                        {
                            _604 = false;
                        }
                        float3 _614;
                        if (_604)
                        {
                            _614 = _478 + (LightingUniforms.lighting.lights[_485].specular.xyz * (powr(_597, LightingUniforms.lighting.materialPower.x) * _567));
                        }
                        else
                        {
                            _614 = _478;
                        }
                        _615 = _614;
                    }
                    else
                    {
                        _615 = _478;
                    }
                    _630 = _615;
                }
                _479 = _630;
                _482 = _481 + (LightingUniforms.lighting.lights[_485].diffuse.xyz * (_570 * _567));
            }
            else
            {
                _479 = _478;
                _482 = _481;
            }
        }
        float4 _672;
        if (_370.w > 0.0)
        {
            _672 = float4(fast::clamp((_370.xyz * _478) * (2.0 * fast::clamp(precise::max(_404.x, precise::max(_404.y, _404.z)), 0.0, 1.0)), float3(0.0), float3(1.0)), 0.0);
        }
        else
        {
            _672 = float4(fast::clamp(_427.xyz * _478, float3(0.0), float3(1.0)), 0.0);
        }
        _674 = _371;
        _675 = _372;
        _676 = float4(fast::clamp(((_450.xyz * _483) + (_404.xyz * _481)) + _473.xyz, float3(0.0), float3(1.0)), fast::clamp(_404.w, 0.0, 1.0));
        _677 = _672.xyz;
    }
    else
    {
        _674 = 1.0;
        _675 = float4(0.0);
        _676 = in.in_var_TEXCOORD0;
        _677 = in.in_var_TEXCOORD1.xyz;
    }
    float4 _681 = float4(_677, 1.0);
    spvUnsafeArray<float4, 3> _150;
    _150[0] = in.in_var_TEXCOORD2;
    _150[1] = in.in_var_TEXCOORD3;
    _150[2] = in.in_var_TEXCOORD4;
    float2 _803;
    if (PixelUniforms.waterFlags.z != 0)
    {
        bool _692 = PixelUniforms.waterFlags.x == 0;
        uint _717;
        uint _718;
        if (_692)
        {
            uint2 _714 = uint2(texture0.get_width(), texture0.get_height());
            _717 = _714.y;
            _718 = _714.x;
        }
        else
        {
            uint _710;
            uint _711;
            if (PixelUniforms.waterFlags.x == 1)
            {
                uint2 _707 = uint2(texture1.get_width(), texture1.get_height());
                _710 = _707.y;
                _711 = _707.x;
            }
            else
            {
                uint2 _702 = uint2(texture2.get_width(), texture2.get_height());
                _710 = _702.y;
                _711 = _702.x;
            }
            _717 = _710;
            _718 = _711;
        }
        float2 _723 = float2(1.0) / precise::max(float2(float(_718), float(_717)), float2(1.0));
        float2 _738 = ((_150[PixelUniforms.waterFlags.x].xy / float2((_150[PixelUniforms.waterFlags.x].w != 0.0) ? _150[PixelUniforms.waterFlags.x].w : 1.0)) * PixelUniforms.waterWave.x) + PixelUniforms.waterMotion.zw;
        float4 _752;
        do
        {
            if (_692)
            {
                _752 = texture0.sample(texture0Smplr, _738);
                break;
            }
            if (PixelUniforms.waterFlags.x == 1)
            {
                _752 = texture1.sample(texture1Smplr, _738);
                break;
            }
            _752 = texture2.sample(texture2Smplr, _738);
            break;
        } while(false);
        float _754 = dot(_752.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625));
        float2 _758 = _738 + float2(2.0 * _723.x, 0.0);
        float4 _772;
        do
        {
            if (_692)
            {
                _772 = texture0.sample(texture0Smplr, _758);
                break;
            }
            if (PixelUniforms.waterFlags.x == 1)
            {
                _772 = texture1.sample(texture1Smplr, _758);
                break;
            }
            _772 = texture2.sample(texture2Smplr, _758);
            break;
        } while(false);
        float2 _778 = _738 + float2(0.0, 2.0 * _723.y);
        float4 _792;
        do
        {
            if (_692)
            {
                _792 = texture0.sample(texture0Smplr, _778);
                break;
            }
            if (PixelUniforms.waterFlags.x == 1)
            {
                _792 = texture1.sample(texture1Smplr, _778);
                break;
            }
            _792 = texture2.sample(texture2Smplr, _778);
            break;
        } while(false);
        _803 = PixelUniforms.waterMotion.xy + (float2(dot(_772.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)) - _754, dot(_792.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)) - _754) * PixelUniforms.waterWave.y);
    }
    else
    {
        _803 = float2(0.0);
    }
    int _806 = int(PixelUniforms.waterFrame.y);
    bool _809 = PixelUniforms.waterFrame.z != 0.0;
    float4 _834;
    if (_809)
    {
        _834 = texture4.sample(texture4Smplr, (((_150[_806].xy / float2((_150[_806].w != 0.0) ? _150[_806].w : 1.0)) + select(float2(0.0), _803, bool2(_806 == PixelUniforms.waterFlags.x))) + (PixelUniforms.waterDrift.xy * (1.0 - PixelUniforms.waterFrame.x))));
    }
    else
    {
        _834 = float4(0.0);
    }
    bool _840 = 0 == PixelUniforms.waterFlags.x;
    bool _846;
    if (_809)
    {
        _846 = _806 == 0;
    }
    else
    {
        _846 = false;
    }
    float2 _857;
    if (_846)
    {
        _857 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
    }
    else
    {
        _857 = float2(0.0);
    }
    int _869;
    float4 _943;
    do
    {
        float2 _867 = (_150[0].xy / float2((_150[0].w != 0.0) ? _150[0].w : 1.0)) + (select(float2(0.0), _803, bool2(_840)) + _857);
        _869 = PixelUniforms.coverage.y;
        if ((_869 & 1) != 0)
        {
            uint2 _876 = uint2(texture0.get_width(), texture0.get_height());
            float2 _881 = float2(float(_876.x), float(_876.y));
            float2 _883 = (_867 * _881) - float2(0.5);
            float2 _884 = fract(_883);
            float2 _885 = _883 - _884;
            float2 _886 = _884 * _884;
            float2 _887 = _886 * _884;
            float2 _888 = _884 * 3.0;
            float2 _890 = _886 * 3.0;
            float2 _896 = _887 * 3.0;
            float2 _898 = ((float2(4.0) - (_886 * 6.0)) + _896) * float2(0.16666667163372039794921875);
            float2 _903 = _887 * float2(0.16666667163372039794921875);
            float2 _904 = ((((float2(1.0) - _888) + _890) - _887) * float2(0.16666667163372039794921875)) + _898;
            float2 _905 = ((((float2(1.0) + _888) + _890) - _896) * float2(0.16666667163372039794921875)) + _903;
            float2 _909 = ((_885 - float2(0.5)) + (_898 / _904)) / _881;
            float2 _913 = ((_885 + float2(1.5)) + (_903 / _905)) / _881;
            float _918 = _904.x;
            float _924 = _905.x;
            _943 = (((texture0.sample(texture0Smplr, _909) * _918) + (texture0.sample(texture0Smplr, float2(_913.x, _909.y)) * _924)) * _904.y) + (((texture0.sample(texture0Smplr, float2(_909.x, _913.y)) * _918) + (texture0.sample(texture0Smplr, _913) * _924)) * _905.y);
            break;
        }
        _943 = texture0.sample(texture0Smplr, _867);
        break;
    } while(false);
    bool _947;
    if (_809)
    {
        _947 = 0 == _806;
    }
    else
    {
        _947 = false;
    }
    float4 _954;
    if (_947)
    {
        _954 = mix(_943, _834, float4(PixelUniforms.waterFrame.x));
    }
    else
    {
        _954 = _943;
    }
    float4 _968;
    float3 _969;
    if (PixelUniforms.surfaceMaps.z != 0)
    {
        float3 _966 = _954.xyz * _674;
        _968 = float4(_966.x, _966.y, _966.z, _954.w);
        _969 = fast::clamp(_677 + ((_675.xyz * _954.xyz) * 2.0), float3(0.0), float3(1.0));
    }
    else
    {
        _968 = _954;
        _969 = _677;
    }
    int _971 = PixelUniforms.colorStage[0].y & 15;
    bool _978;
    if (_971 != 2)
    {
        _978 = (PixelUniforms.colorStage[0].z & 15) == 2;
    }
    else
    {
        _978 = true;
    }
    bool _996;
    if (!_978)
    {
        bool _995;
        if (PixelUniforms.alphaStage[0].x != 1)
        {
            bool _994;
            if ((PixelUniforms.alphaStage[0].y & 15) != 2)
            {
                _994 = (PixelUniforms.alphaStage[0].z & 15) == 2;
            }
            else
            {
                _994 = true;
            }
            _995 = _994;
        }
        else
        {
            _995 = false;
        }
        _996 = _995;
    }
    else
    {
        _996 = true;
    }
    bool _1005;
    if (PixelUniforms.colorStage[0].x != 1)
    {
        _1005 = !((PixelUniforms.colorStage[0].w == 0) ? _996 : false);
    }
    else
    {
        _1005 = false;
    }
    bool _1013;
    if (_1005)
    {
        bool _1012;
        if (PixelUniforms.colorStage[0].x != 22)
        {
            _1012 = PixelUniforms.colorStage[0].x == 23;
        }
        else
        {
            _1012 = true;
        }
        _1013 = _1012;
    }
    else
    {
        _1013 = false;
    }
    bool _1017;
    if (_1005)
    {
        _1017 = !_1013;
    }
    else
    {
        _1017 = false;
    }
    float4 _1298;
    if (_1017)
    {
        float4 _1029;
        switch (_971)
        {
            case 0:
            {
                _1029 = _676;
                break;
            }
            case 1:
            {
                _1029 = _676;
                break;
            }
            case 2:
            {
                _1029 = _968;
                break;
            }
            case 3:
            {
                _1029 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1029 = _681;
                break;
            }
            default:
            {
                _1029 = float4(0.0);
                break;
            }
        }
        float4 _1035;
        if ((PixelUniforms.colorStage[0].y & 32) != 0)
        {
            _1035 = _1029.wwww;
        }
        else
        {
            _1035 = _1029;
        }
        float4 _1041;
        if ((PixelUniforms.colorStage[0].y & 16) != 0)
        {
            _1041 = float4(1.0) - _1035;
        }
        else
        {
            _1041 = _1035;
        }
        float4 _1053;
        switch (PixelUniforms.colorStage[0].z & 15)
        {
            case 0:
            {
                _1053 = _676;
                break;
            }
            case 1:
            {
                _1053 = _676;
                break;
            }
            case 2:
            {
                _1053 = _968;
                break;
            }
            case 3:
            {
                _1053 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1053 = _681;
                break;
            }
            default:
            {
                _1053 = float4(0.0);
                break;
            }
        }
        float4 _1059;
        if ((PixelUniforms.colorStage[0].z & 32) != 0)
        {
            _1059 = _1053.wwww;
        }
        else
        {
            _1059 = _1053;
        }
        float4 _1065;
        if ((PixelUniforms.colorStage[0].z & 16) != 0)
        {
            _1065 = float4(1.0) - _1059;
        }
        else
        {
            _1065 = _1059;
        }
        float4 _1168;
        switch (PixelUniforms.colorStage[0].x)
        {
            case 2:
            {
                _1168 = _1041;
                break;
            }
            case 3:
            {
                _1168 = _1065;
                break;
            }
            case 4:
            {
                _1168 = _1041 * _1065;
                break;
            }
            case 5:
            {
                _1168 = (_1041 * _1065) * 2.0;
                break;
            }
            case 6:
            {
                _1168 = (_1041 * _1065) * 4.0;
                break;
            }
            case 7:
            {
                _1168 = _1041 + _1065;
                break;
            }
            case 8:
            {
                _1168 = (_1041 + _1065) - float4(0.5);
                break;
            }
            case 9:
            {
                _1168 = ((_1041 + _1065) - float4(0.5)) * 2.0;
                break;
            }
            case 10:
            {
                _1168 = _1041 - _1065;
                break;
            }
            case 11:
            {
                _1168 = (_1041 + _1065) - (_1041 * _1065);
                break;
            }
            case 12:
            {
                _1168 = mix(_1065, _1041, float4(_676.w));
                break;
            }
            case 13:
            {
                _1168 = mix(_1065, _1041, float4(_968.w));
                break;
            }
            case 14:
            {
                _1168 = mix(_1065, _1041, float4(PixelUniforms.textureFactor.w));
                break;
            }
            case 15:
            {
                _1168 = _1041 + (_1065 * (1.0 - _968.w));
                break;
            }
            case 16:
            {
                _1168 = mix(_1065, _1041, float4(_676.w));
                break;
            }
            case 18:
            {
                _1168 = float4(_1041.xyz + (_1065.xyz * _1041.w), _145);
                break;
            }
            case 19:
            {
                _1168 = float4((_1041.xyz * _1065.xyz) + float3(_1041.w), _145);
                break;
            }
            case 20:
            {
                _1168 = float4((_1065.xyz * (1.0 - _1041.w)) + _1041.xyz, _145);
                break;
            }
            case 21:
            {
                _1168 = float4(((float3(1.0) - _1041.xyz) * _1065.xyz) + float3(_1041.w), _145);
                break;
            }
            case 24:
            {
                _1168 = float4(fast::clamp(dot(_1041.xyz - float3(0.5), _1065.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                break;
            }
            default:
            {
                _1168 = _676;
                break;
            }
        }
        float _1292;
        if (PixelUniforms.alphaStage[0].x != 1)
        {
            float4 _1185;
            switch (PixelUniforms.alphaStage[0].y & 15)
            {
                case 0:
                {
                    _1185 = _676;
                    break;
                }
                case 1:
                {
                    _1185 = _676;
                    break;
                }
                case 2:
                {
                    _1185 = _968;
                    break;
                }
                case 3:
                {
                    _1185 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1185 = _681;
                    break;
                }
                default:
                {
                    _1185 = float4(0.0);
                    break;
                }
            }
            float4 _1191;
            if ((PixelUniforms.alphaStage[0].y & 32) != 0)
            {
                _1191 = _1185.wwww;
            }
            else
            {
                _1191 = _1185;
            }
            float4 _1197;
            if ((PixelUniforms.alphaStage[0].y & 16) != 0)
            {
                _1197 = float4(1.0) - _1191;
            }
            else
            {
                _1197 = _1191;
            }
            float4 _1209;
            switch (PixelUniforms.alphaStage[0].z & 15)
            {
                case 0:
                {
                    _1209 = _676;
                    break;
                }
                case 1:
                {
                    _1209 = _676;
                    break;
                }
                case 2:
                {
                    _1209 = _968;
                    break;
                }
                case 3:
                {
                    _1209 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1209 = _681;
                    break;
                }
                default:
                {
                    _1209 = float4(0.0);
                    break;
                }
            }
            float4 _1215;
            if ((PixelUniforms.alphaStage[0].z & 32) != 0)
            {
                _1215 = _1209.wwww;
            }
            else
            {
                _1215 = _1209;
            }
            float4 _1221;
            if ((PixelUniforms.alphaStage[0].z & 16) != 0)
            {
                _1221 = float4(1.0) - _1215;
            }
            else
            {
                _1221 = _1215;
            }
            float4 _1290;
            switch (PixelUniforms.alphaStage[0].x)
            {
                case 2:
                {
                    _1290 = _1197;
                    break;
                }
                case 3:
                {
                    _1290 = _1221;
                    break;
                }
                case 4:
                {
                    _1290 = _1197 * _1221;
                    break;
                }
                case 5:
                {
                    _1290 = (_1197 * _1221) * 2.0;
                    break;
                }
                case 6:
                {
                    _1290 = (_1197 * _1221) * 4.0;
                    break;
                }
                case 7:
                {
                    _1290 = _1197 + _1221;
                    break;
                }
                case 8:
                {
                    _1290 = (_1197 + _1221) - float4(0.5);
                    break;
                }
                case 9:
                {
                    _1290 = ((_1197 + _1221) - float4(0.5)) * 2.0;
                    break;
                }
                case 10:
                {
                    _1290 = _1197 - _1221;
                    break;
                }
                case 11:
                {
                    _1290 = (_1197 + _1221) - (_1197 * _1221);
                    break;
                }
                case 12:
                {
                    _1290 = mix(_1221, _1197, float4(_676.w));
                    break;
                }
                case 13:
                {
                    _1290 = mix(_1221, _1197, float4(_968.w));
                    break;
                }
                case 14:
                {
                    _1290 = mix(_1221, _1197, float4(PixelUniforms.textureFactor.w));
                    break;
                }
                case 15:
                {
                    _1290 = _1197 + (_1221 * (1.0 - _968.w));
                    break;
                }
                case 16:
                {
                    _1290 = mix(_1221, _1197, float4(_676.w));
                    break;
                }
                case 18:
                {
                    _1290 = float4(_147, _147, _147, _1197.w);
                    break;
                }
                case 19:
                {
                    _1290 = float4(_147, _147, _147, _1197.w);
                    break;
                }
                case 20:
                {
                    _1290 = float4(_147, _147, _147, _1197.w);
                    break;
                }
                case 21:
                {
                    _1290 = float4(_147, _147, _147, _1197.w);
                    break;
                }
                case 24:
                {
                    _1290 = float4(fast::clamp(dot(_1197.xyz - float3(0.5), _1221.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                    break;
                }
                default:
                {
                    _1290 = _676;
                    break;
                }
            }
            _1292 = _1290.w;
        }
        else
        {
            _1292 = _676.w;
        }
        _1298 = fast::clamp(float4(_1168.xyz, _1292), float4(0.0), float4(1.0));
    }
    else
    {
        _1298 = _676;
    }
    float2 _1317;
    if (_1013)
    {
        _1317 = float2((PixelUniforms.bumpMatrix[0].x * _968.x) + (PixelUniforms.bumpMatrix[0].z * _968.y), (PixelUniforms.bumpMatrix[0].y * _968.x) + (PixelUniforms.bumpMatrix[0].w * _968.y));
    }
    else
    {
        _1317 = float2(0.0);
    }
    bool _1323 = 1 == PixelUniforms.waterFlags.x;
    bool _1330;
    if (_809)
    {
        _1330 = _806 == 1;
    }
    else
    {
        _1330 = false;
    }
    float2 _1341;
    if (_1330)
    {
        _1341 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
    }
    else
    {
        _1341 = float2(0.0);
    }
    float4 _1425;
    do
    {
        float2 _1351 = (_150[1].xy / float2((_150[1].w != 0.0) ? _150[1].w : 1.0)) + ((_1317 + select(float2(0.0), _803, bool2(_1323))) + _1341);
        if ((_869 & 2) != 0)
        {
            uint2 _1358 = uint2(texture1.get_width(), texture1.get_height());
            float2 _1363 = float2(float(_1358.x), float(_1358.y));
            float2 _1365 = (_1351 * _1363) - float2(0.5);
            float2 _1366 = fract(_1365);
            float2 _1367 = _1365 - _1366;
            float2 _1368 = _1366 * _1366;
            float2 _1369 = _1368 * _1366;
            float2 _1370 = _1366 * 3.0;
            float2 _1372 = _1368 * 3.0;
            float2 _1378 = _1369 * 3.0;
            float2 _1380 = ((float2(4.0) - (_1368 * 6.0)) + _1378) * float2(0.16666667163372039794921875);
            float2 _1385 = _1369 * float2(0.16666667163372039794921875);
            float2 _1386 = ((((float2(1.0) - _1370) + _1372) - _1369) * float2(0.16666667163372039794921875)) + _1380;
            float2 _1387 = ((((float2(1.0) + _1370) + _1372) - _1378) * float2(0.16666667163372039794921875)) + _1385;
            float2 _1391 = ((_1367 - float2(0.5)) + (_1380 / _1386)) / _1363;
            float2 _1395 = ((_1367 + float2(1.5)) + (_1385 / _1387)) / _1363;
            float _1400 = _1386.x;
            float _1406 = _1387.x;
            _1425 = (((texture1.sample(texture1Smplr, _1391) * _1400) + (texture1.sample(texture1Smplr, float2(_1395.x, _1391.y)) * _1406)) * _1386.y) + (((texture1.sample(texture1Smplr, float2(_1391.x, _1395.y)) * _1400) + (texture1.sample(texture1Smplr, _1395) * _1406)) * _1387.y);
            break;
        }
        _1425 = texture1.sample(texture1Smplr, _1351);
        break;
    } while(false);
    bool _1429;
    if (_809)
    {
        _1429 = 1 == _806;
    }
    else
    {
        _1429 = false;
    }
    float4 _1436;
    if (_1429)
    {
        _1436 = mix(_1425, _834, float4(PixelUniforms.waterFrame.x));
    }
    else
    {
        _1436 = _1425;
    }
    int _1438 = PixelUniforms.colorStage[1].y & 15;
    bool _1445;
    if (_1438 != 2)
    {
        _1445 = (PixelUniforms.colorStage[1].z & 15) == 2;
    }
    else
    {
        _1445 = true;
    }
    bool _1463;
    if (!_1445)
    {
        bool _1462;
        if (PixelUniforms.alphaStage[1].x != 1)
        {
            bool _1461;
            if ((PixelUniforms.alphaStage[1].y & 15) != 2)
            {
                _1461 = (PixelUniforms.alphaStage[1].z & 15) == 2;
            }
            else
            {
                _1461 = true;
            }
            _1462 = _1461;
        }
        else
        {
            _1462 = false;
        }
        _1463 = _1462;
    }
    else
    {
        _1463 = true;
    }
    bool _1468;
    if (_1005)
    {
        _1468 = PixelUniforms.colorStage[1].x != 1;
    }
    else
    {
        _1468 = false;
    }
    bool _1475;
    if (_1468)
    {
        _1475 = !((PixelUniforms.colorStage[1].w == 0) ? _1463 : false);
    }
    else
    {
        _1475 = false;
    }
    bool _1484;
    if (_1475)
    {
        bool _1483;
        if (PixelUniforms.colorStage[1].x != 22)
        {
            _1483 = PixelUniforms.colorStage[1].x == 23;
        }
        else
        {
            _1483 = true;
        }
        _1484 = _1483;
    }
    else
    {
        _1484 = false;
    }
    bool _1488;
    if (_1475)
    {
        _1488 = !_1484;
    }
    else
    {
        _1488 = false;
    }
    float4 _1771;
    if (_1488)
    {
        float4 _1501;
        switch (_1438)
        {
            case 0:
            {
                _1501 = _676;
                break;
            }
            case 1:
            {
                _1501 = _1298;
                break;
            }
            case 2:
            {
                _1501 = _1436;
                break;
            }
            case 3:
            {
                _1501 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1501 = _681;
                break;
            }
            default:
            {
                _1501 = float4(0.0);
                break;
            }
        }
        float4 _1507;
        if ((PixelUniforms.colorStage[1].y & 32) != 0)
        {
            _1507 = _1501.wwww;
        }
        else
        {
            _1507 = _1501;
        }
        float4 _1513;
        if ((PixelUniforms.colorStage[1].y & 16) != 0)
        {
            _1513 = float4(1.0) - _1507;
        }
        else
        {
            _1513 = _1507;
        }
        float4 _1525;
        switch (PixelUniforms.colorStage[1].z & 15)
        {
            case 0:
            {
                _1525 = _676;
                break;
            }
            case 1:
            {
                _1525 = _1298;
                break;
            }
            case 2:
            {
                _1525 = _1436;
                break;
            }
            case 3:
            {
                _1525 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1525 = _681;
                break;
            }
            default:
            {
                _1525 = float4(0.0);
                break;
            }
        }
        float4 _1531;
        if ((PixelUniforms.colorStage[1].z & 32) != 0)
        {
            _1531 = _1525.wwww;
        }
        else
        {
            _1531 = _1525;
        }
        float4 _1537;
        if ((PixelUniforms.colorStage[1].z & 16) != 0)
        {
            _1537 = float4(1.0) - _1531;
        }
        else
        {
            _1537 = _1531;
        }
        float4 _1640;
        switch (PixelUniforms.colorStage[1].x)
        {
            case 2:
            {
                _1640 = _1513;
                break;
            }
            case 3:
            {
                _1640 = _1537;
                break;
            }
            case 4:
            {
                _1640 = _1513 * _1537;
                break;
            }
            case 5:
            {
                _1640 = (_1513 * _1537) * 2.0;
                break;
            }
            case 6:
            {
                _1640 = (_1513 * _1537) * 4.0;
                break;
            }
            case 7:
            {
                _1640 = _1513 + _1537;
                break;
            }
            case 8:
            {
                _1640 = (_1513 + _1537) - float4(0.5);
                break;
            }
            case 9:
            {
                _1640 = ((_1513 + _1537) - float4(0.5)) * 2.0;
                break;
            }
            case 10:
            {
                _1640 = _1513 - _1537;
                break;
            }
            case 11:
            {
                _1640 = (_1513 + _1537) - (_1513 * _1537);
                break;
            }
            case 12:
            {
                _1640 = mix(_1537, _1513, float4(_676.w));
                break;
            }
            case 13:
            {
                _1640 = mix(_1537, _1513, float4(_1436.w));
                break;
            }
            case 14:
            {
                _1640 = mix(_1537, _1513, float4(PixelUniforms.textureFactor.w));
                break;
            }
            case 15:
            {
                _1640 = _1513 + (_1537 * (1.0 - _1436.w));
                break;
            }
            case 16:
            {
                _1640 = mix(_1537, _1513, float4(_1298.w));
                break;
            }
            case 18:
            {
                _1640 = float4(_1513.xyz + (_1537.xyz * _1513.w), _145);
                break;
            }
            case 19:
            {
                _1640 = float4((_1513.xyz * _1537.xyz) + float3(_1513.w), _145);
                break;
            }
            case 20:
            {
                _1640 = float4((_1537.xyz * (1.0 - _1513.w)) + _1513.xyz, _145);
                break;
            }
            case 21:
            {
                _1640 = float4(((float3(1.0) - _1513.xyz) * _1537.xyz) + float3(_1513.w), _145);
                break;
            }
            case 24:
            {
                _1640 = float4(fast::clamp(dot(_1513.xyz - float3(0.5), _1537.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                break;
            }
            default:
            {
                _1640 = _1298;
                break;
            }
        }
        float _1765;
        if (PixelUniforms.alphaStage[1].x != 1)
        {
            float4 _1657;
            switch (PixelUniforms.alphaStage[1].y & 15)
            {
                case 0:
                {
                    _1657 = _676;
                    break;
                }
                case 1:
                {
                    _1657 = _1298;
                    break;
                }
                case 2:
                {
                    _1657 = _1436;
                    break;
                }
                case 3:
                {
                    _1657 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1657 = _681;
                    break;
                }
                default:
                {
                    _1657 = float4(0.0);
                    break;
                }
            }
            float4 _1663;
            if ((PixelUniforms.alphaStage[1].y & 32) != 0)
            {
                _1663 = _1657.wwww;
            }
            else
            {
                _1663 = _1657;
            }
            float4 _1669;
            if ((PixelUniforms.alphaStage[1].y & 16) != 0)
            {
                _1669 = float4(1.0) - _1663;
            }
            else
            {
                _1669 = _1663;
            }
            float4 _1681;
            switch (PixelUniforms.alphaStage[1].z & 15)
            {
                case 0:
                {
                    _1681 = _676;
                    break;
                }
                case 1:
                {
                    _1681 = _1298;
                    break;
                }
                case 2:
                {
                    _1681 = _1436;
                    break;
                }
                case 3:
                {
                    _1681 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1681 = _681;
                    break;
                }
                default:
                {
                    _1681 = float4(0.0);
                    break;
                }
            }
            float4 _1687;
            if ((PixelUniforms.alphaStage[1].z & 32) != 0)
            {
                _1687 = _1681.wwww;
            }
            else
            {
                _1687 = _1681;
            }
            float4 _1693;
            if ((PixelUniforms.alphaStage[1].z & 16) != 0)
            {
                _1693 = float4(1.0) - _1687;
            }
            else
            {
                _1693 = _1687;
            }
            float4 _1763;
            switch (PixelUniforms.alphaStage[1].x)
            {
                case 2:
                {
                    _1763 = _1669;
                    break;
                }
                case 3:
                {
                    _1763 = _1693;
                    break;
                }
                case 4:
                {
                    _1763 = _1669 * _1693;
                    break;
                }
                case 5:
                {
                    _1763 = (_1669 * _1693) * 2.0;
                    break;
                }
                case 6:
                {
                    _1763 = (_1669 * _1693) * 4.0;
                    break;
                }
                case 7:
                {
                    _1763 = _1669 + _1693;
                    break;
                }
                case 8:
                {
                    _1763 = (_1669 + _1693) - float4(0.5);
                    break;
                }
                case 9:
                {
                    _1763 = ((_1669 + _1693) - float4(0.5)) * 2.0;
                    break;
                }
                case 10:
                {
                    _1763 = _1669 - _1693;
                    break;
                }
                case 11:
                {
                    _1763 = (_1669 + _1693) - (_1669 * _1693);
                    break;
                }
                case 12:
                {
                    _1763 = mix(_1693, _1669, float4(_676.w));
                    break;
                }
                case 13:
                {
                    _1763 = mix(_1693, _1669, float4(_1436.w));
                    break;
                }
                case 14:
                {
                    _1763 = mix(_1693, _1669, float4(PixelUniforms.textureFactor.w));
                    break;
                }
                case 15:
                {
                    _1763 = _1669 + (_1693 * (1.0 - _1436.w));
                    break;
                }
                case 16:
                {
                    _1763 = mix(_1693, _1669, float4(_1298.w));
                    break;
                }
                case 18:
                {
                    _1763 = float4(_147, _147, _147, _1669.w);
                    break;
                }
                case 19:
                {
                    _1763 = float4(_147, _147, _147, _1669.w);
                    break;
                }
                case 20:
                {
                    _1763 = float4(_147, _147, _147, _1669.w);
                    break;
                }
                case 21:
                {
                    _1763 = float4(_147, _147, _147, _1669.w);
                    break;
                }
                case 24:
                {
                    _1763 = float4(fast::clamp(dot(_1669.xyz - float3(0.5), _1693.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                    break;
                }
                default:
                {
                    _1763 = _1298;
                    break;
                }
            }
            _1765 = _1763.w;
        }
        else
        {
            _1765 = _1298.w;
        }
        _1771 = fast::clamp(float4(_1640.xyz, _1765), float4(0.0), float4(1.0));
    }
    else
    {
        _1771 = _1298;
    }
    float2 _1790;
    if (_1484)
    {
        _1790 = float2((PixelUniforms.bumpMatrix[1].x * _1436.x) + (PixelUniforms.bumpMatrix[1].z * _1436.y), (PixelUniforms.bumpMatrix[1].y * _1436.x) + (PixelUniforms.bumpMatrix[1].w * _1436.y));
    }
    else
    {
        _1790 = float2(0.0);
    }
    bool _1803;
    if (_809)
    {
        _1803 = _806 == 2;
    }
    else
    {
        _1803 = false;
    }
    float2 _1814;
    if (_1803)
    {
        _1814 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
    }
    else
    {
        _1814 = float2(0.0);
    }
    float4 _1898;
    do
    {
        float2 _1824 = (_150[2].xy / float2((_150[2].w != 0.0) ? _150[2].w : 1.0)) + ((_1790 + select(float2(0.0), _803, bool2(2 == PixelUniforms.waterFlags.x))) + _1814);
        if ((_869 & 4) != 0)
        {
            uint2 _1831 = uint2(texture2.get_width(), texture2.get_height());
            float2 _1836 = float2(float(_1831.x), float(_1831.y));
            float2 _1838 = (_1824 * _1836) - float2(0.5);
            float2 _1839 = fract(_1838);
            float2 _1840 = _1838 - _1839;
            float2 _1841 = _1839 * _1839;
            float2 _1842 = _1841 * _1839;
            float2 _1843 = _1839 * 3.0;
            float2 _1845 = _1841 * 3.0;
            float2 _1851 = _1842 * 3.0;
            float2 _1853 = ((float2(4.0) - (_1841 * 6.0)) + _1851) * float2(0.16666667163372039794921875);
            float2 _1858 = _1842 * float2(0.16666667163372039794921875);
            float2 _1859 = ((((float2(1.0) - _1843) + _1845) - _1842) * float2(0.16666667163372039794921875)) + _1853;
            float2 _1860 = ((((float2(1.0) + _1843) + _1845) - _1851) * float2(0.16666667163372039794921875)) + _1858;
            float2 _1864 = ((_1840 - float2(0.5)) + (_1853 / _1859)) / _1836;
            float2 _1868 = ((_1840 + float2(1.5)) + (_1858 / _1860)) / _1836;
            float _1873 = _1859.x;
            float _1879 = _1860.x;
            _1898 = (((texture2.sample(texture2Smplr, _1864) * _1873) + (texture2.sample(texture2Smplr, float2(_1868.x, _1864.y)) * _1879)) * _1859.y) + (((texture2.sample(texture2Smplr, float2(_1864.x, _1868.y)) * _1873) + (texture2.sample(texture2Smplr, _1868) * _1879)) * _1860.y);
            break;
        }
        _1898 = texture2.sample(texture2Smplr, _1824);
        break;
    } while(false);
    bool _1902;
    if (_809)
    {
        _1902 = 2 == _806;
    }
    else
    {
        _1902 = false;
    }
    float4 _1909;
    if (_1902)
    {
        _1909 = mix(_1898, _834, float4(PixelUniforms.waterFrame.x));
    }
    else
    {
        _1909 = _1898;
    }
    int _1911 = PixelUniforms.colorStage[2].y & 15;
    bool _1918;
    if (_1911 != 2)
    {
        _1918 = (PixelUniforms.colorStage[2].z & 15) == 2;
    }
    else
    {
        _1918 = true;
    }
    bool _1936;
    if (!_1918)
    {
        bool _1935;
        if (PixelUniforms.alphaStage[2].x != 1)
        {
            bool _1934;
            if ((PixelUniforms.alphaStage[2].y & 15) != 2)
            {
                _1934 = (PixelUniforms.alphaStage[2].z & 15) == 2;
            }
            else
            {
                _1934 = true;
            }
            _1935 = _1934;
        }
        else
        {
            _1935 = false;
        }
        _1936 = _1935;
    }
    else
    {
        _1936 = true;
    }
    bool _1941;
    if (_1475)
    {
        _1941 = PixelUniforms.colorStage[2].x != 1;
    }
    else
    {
        _1941 = false;
    }
    bool _1948;
    if (_1941)
    {
        _1948 = !((PixelUniforms.colorStage[2].w == 0) ? _1936 : false);
    }
    else
    {
        _1948 = false;
    }
    bool _1957;
    if (_1948)
    {
        bool _1956;
        if (PixelUniforms.colorStage[2].x != 22)
        {
            _1956 = PixelUniforms.colorStage[2].x == 23;
        }
        else
        {
            _1956 = true;
        }
        _1957 = _1956;
    }
    else
    {
        _1957 = false;
    }
    bool _1961;
    if (_1948)
    {
        _1961 = !_1957;
    }
    else
    {
        _1961 = false;
    }
    float4 _2244;
    if (_1961)
    {
        float4 _1974;
        switch (_1911)
        {
            case 0:
            {
                _1974 = _676;
                break;
            }
            case 1:
            {
                _1974 = _1771;
                break;
            }
            case 2:
            {
                _1974 = _1909;
                break;
            }
            case 3:
            {
                _1974 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1974 = _681;
                break;
            }
            default:
            {
                _1974 = float4(0.0);
                break;
            }
        }
        float4 _1980;
        if ((PixelUniforms.colorStage[2].y & 32) != 0)
        {
            _1980 = _1974.wwww;
        }
        else
        {
            _1980 = _1974;
        }
        float4 _1986;
        if ((PixelUniforms.colorStage[2].y & 16) != 0)
        {
            _1986 = float4(1.0) - _1980;
        }
        else
        {
            _1986 = _1980;
        }
        float4 _1998;
        switch (PixelUniforms.colorStage[2].z & 15)
        {
            case 0:
            {
                _1998 = _676;
                break;
            }
            case 1:
            {
                _1998 = _1771;
                break;
            }
            case 2:
            {
                _1998 = _1909;
                break;
            }
            case 3:
            {
                _1998 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1998 = _681;
                break;
            }
            default:
            {
                _1998 = float4(0.0);
                break;
            }
        }
        float4 _2004;
        if ((PixelUniforms.colorStage[2].z & 32) != 0)
        {
            _2004 = _1998.wwww;
        }
        else
        {
            _2004 = _1998;
        }
        float4 _2010;
        if ((PixelUniforms.colorStage[2].z & 16) != 0)
        {
            _2010 = float4(1.0) - _2004;
        }
        else
        {
            _2010 = _2004;
        }
        float4 _2113;
        switch (PixelUniforms.colorStage[2].x)
        {
            case 2:
            {
                _2113 = _1986;
                break;
            }
            case 3:
            {
                _2113 = _2010;
                break;
            }
            case 4:
            {
                _2113 = _1986 * _2010;
                break;
            }
            case 5:
            {
                _2113 = (_1986 * _2010) * 2.0;
                break;
            }
            case 6:
            {
                _2113 = (_1986 * _2010) * 4.0;
                break;
            }
            case 7:
            {
                _2113 = _1986 + _2010;
                break;
            }
            case 8:
            {
                _2113 = (_1986 + _2010) - float4(0.5);
                break;
            }
            case 9:
            {
                _2113 = ((_1986 + _2010) - float4(0.5)) * 2.0;
                break;
            }
            case 10:
            {
                _2113 = _1986 - _2010;
                break;
            }
            case 11:
            {
                _2113 = (_1986 + _2010) - (_1986 * _2010);
                break;
            }
            case 12:
            {
                _2113 = mix(_2010, _1986, float4(_676.w));
                break;
            }
            case 13:
            {
                _2113 = mix(_2010, _1986, float4(_1909.w));
                break;
            }
            case 14:
            {
                _2113 = mix(_2010, _1986, float4(PixelUniforms.textureFactor.w));
                break;
            }
            case 15:
            {
                _2113 = _1986 + (_2010 * (1.0 - _1909.w));
                break;
            }
            case 16:
            {
                _2113 = mix(_2010, _1986, float4(_1771.w));
                break;
            }
            case 18:
            {
                _2113 = float4(_1986.xyz + (_2010.xyz * _1986.w), _145);
                break;
            }
            case 19:
            {
                _2113 = float4((_1986.xyz * _2010.xyz) + float3(_1986.w), _145);
                break;
            }
            case 20:
            {
                _2113 = float4((_2010.xyz * (1.0 - _1986.w)) + _1986.xyz, _145);
                break;
            }
            case 21:
            {
                _2113 = float4(((float3(1.0) - _1986.xyz) * _2010.xyz) + float3(_1986.w), _145);
                break;
            }
            case 24:
            {
                _2113 = float4(fast::clamp(dot(_1986.xyz - float3(0.5), _2010.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                break;
            }
            default:
            {
                _2113 = _1771;
                break;
            }
        }
        float _2238;
        if (PixelUniforms.alphaStage[2].x != 1)
        {
            float4 _2130;
            switch (PixelUniforms.alphaStage[2].y & 15)
            {
                case 0:
                {
                    _2130 = _676;
                    break;
                }
                case 1:
                {
                    _2130 = _1771;
                    break;
                }
                case 2:
                {
                    _2130 = _1909;
                    break;
                }
                case 3:
                {
                    _2130 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _2130 = _681;
                    break;
                }
                default:
                {
                    _2130 = float4(0.0);
                    break;
                }
            }
            float4 _2136;
            if ((PixelUniforms.alphaStage[2].y & 32) != 0)
            {
                _2136 = _2130.wwww;
            }
            else
            {
                _2136 = _2130;
            }
            float4 _2142;
            if ((PixelUniforms.alphaStage[2].y & 16) != 0)
            {
                _2142 = float4(1.0) - _2136;
            }
            else
            {
                _2142 = _2136;
            }
            float4 _2154;
            switch (PixelUniforms.alphaStage[2].z & 15)
            {
                case 0:
                {
                    _2154 = _676;
                    break;
                }
                case 1:
                {
                    _2154 = _1771;
                    break;
                }
                case 2:
                {
                    _2154 = _1909;
                    break;
                }
                case 3:
                {
                    _2154 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _2154 = _681;
                    break;
                }
                default:
                {
                    _2154 = float4(0.0);
                    break;
                }
            }
            float4 _2160;
            if ((PixelUniforms.alphaStage[2].z & 32) != 0)
            {
                _2160 = _2154.wwww;
            }
            else
            {
                _2160 = _2154;
            }
            float4 _2166;
            if ((PixelUniforms.alphaStage[2].z & 16) != 0)
            {
                _2166 = float4(1.0) - _2160;
            }
            else
            {
                _2166 = _2160;
            }
            float4 _2236;
            switch (PixelUniforms.alphaStage[2].x)
            {
                case 2:
                {
                    _2236 = _2142;
                    break;
                }
                case 3:
                {
                    _2236 = _2166;
                    break;
                }
                case 4:
                {
                    _2236 = _2142 * _2166;
                    break;
                }
                case 5:
                {
                    _2236 = (_2142 * _2166) * 2.0;
                    break;
                }
                case 6:
                {
                    _2236 = (_2142 * _2166) * 4.0;
                    break;
                }
                case 7:
                {
                    _2236 = _2142 + _2166;
                    break;
                }
                case 8:
                {
                    _2236 = (_2142 + _2166) - float4(0.5);
                    break;
                }
                case 9:
                {
                    _2236 = ((_2142 + _2166) - float4(0.5)) * 2.0;
                    break;
                }
                case 10:
                {
                    _2236 = _2142 - _2166;
                    break;
                }
                case 11:
                {
                    _2236 = (_2142 + _2166) - (_2142 * _2166);
                    break;
                }
                case 12:
                {
                    _2236 = mix(_2166, _2142, float4(_676.w));
                    break;
                }
                case 13:
                {
                    _2236 = mix(_2166, _2142, float4(_1909.w));
                    break;
                }
                case 14:
                {
                    _2236 = mix(_2166, _2142, float4(PixelUniforms.textureFactor.w));
                    break;
                }
                case 15:
                {
                    _2236 = _2142 + (_2166 * (1.0 - _1909.w));
                    break;
                }
                case 16:
                {
                    _2236 = mix(_2166, _2142, float4(_1771.w));
                    break;
                }
                case 18:
                {
                    _2236 = float4(_147, _147, _147, _2142.w);
                    break;
                }
                case 19:
                {
                    _2236 = float4(_147, _147, _147, _2142.w);
                    break;
                }
                case 20:
                {
                    _2236 = float4(_147, _147, _147, _2142.w);
                    break;
                }
                case 21:
                {
                    _2236 = float4(_147, _147, _147, _2142.w);
                    break;
                }
                case 24:
                {
                    _2236 = float4(fast::clamp(dot(_2142.xyz - float3(0.5), _2166.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                    break;
                }
                default:
                {
                    _2236 = _1771;
                    break;
                }
            }
            _2238 = _2236.w;
        }
        else
        {
            _2238 = _1771.w;
        }
        _2244 = fast::clamp(float4(_2113.xyz, _2238), float4(0.0), float4(1.0));
    }
    else
    {
        _2244 = _1771;
    }
    float4 _2254;
    if (PixelUniforms.pixelFlags.y != 0)
    {
        float3 _2252 = fast::clamp(_2244.xyz + _969, float3(0.0), float3(1.0));
        _2254 = float4(_2252.x, _2252.y, _2252.z, _2244.w);
    }
    else
    {
        _2254 = _2244;
    }
    float _2256 = fwidth(_2254.w);
    float4 _2308;
    if (PixelUniforms.coverage.x != 0)
    {
        float _2303 = fast::clamp(((_2254.w - (float(PixelUniforms.pixelFlags.w) * 0.0039215688593685626983642578125)) / precise::max(_2256, 9.9999997473787516355514526367188e-05)) + 0.5, 0.0, 1.0);
        float4 _2304 = _2254;
        _2304.w = _2303;
        if (_2303 <= 0.0)
        {
            discard_fragment();
        }
        _2308 = _2304;
    }
    else
    {
        bool _2292;
        if (PixelUniforms.pixelFlags.z != 0)
        {
            int _2274 = int(floor((fast::clamp(_2254.w, 0.0, 1.0) * 255.0) + 0.5));
            bool _2290;
            switch (PixelUniforms.pixelFlags.z)
            {
                case 1:
                {
                    _2290 = false;
                    break;
                }
                case 2:
                {
                    _2290 = _2274 < PixelUniforms.pixelFlags.w;
                    break;
                }
                case 3:
                {
                    _2290 = _2274 == PixelUniforms.pixelFlags.w;
                    break;
                }
                case 4:
                {
                    _2290 = _2274 <= PixelUniforms.pixelFlags.w;
                    break;
                }
                case 5:
                {
                    _2290 = _2274 > PixelUniforms.pixelFlags.w;
                    break;
                }
                case 6:
                {
                    _2290 = _2274 != PixelUniforms.pixelFlags.w;
                    break;
                }
                case 7:
                {
                    _2290 = _2274 >= PixelUniforms.pixelFlags.w;
                    break;
                }
                default:
                {
                    _2290 = true;
                    break;
                }
            }
            _2292 = !_2290;
        }
        else
        {
            _2292 = false;
        }
        if (_2292)
        {
            discard_fragment();
        }
        _2308 = _2254;
    }
    if (PixelUniforms.dither.z != 0.0)
    {
        int _2318 = int(gl_FragCoord.y);
        int _2320 = (int(gl_FragCoord.x) & 7) ^ (_2318 & 7);
        float _2340 = (float(((((((_2320 & 1) << 5) | ((_2318 & 1) << 4)) | ((_2320 & 2) << 2)) | ((_2318 & 2) << 1)) | ((_2320 & 4) >> 1)) | ((_2318 & 4) >> 2)) + 0.5) * 0.015625;
        bool _2349;
        if ((isunordered(_2340, PixelUniforms.dither.x) || _2340 >= PixelUniforms.dither.x))
        {
            _2349 = _2340 >= PixelUniforms.dither.y;
        }
        else
        {
            _2349 = true;
        }
        if (_2349)
        {
            discard_fragment();
        }
    }
    float4 _2625;
    float _2626;
    if (PixelUniforms.shadow.x != 0)
    {
        float _2621;
        do
        {
            float4 _2362 = float4(in.in_var_TEXCOORD5.xyz, 1.0);
            float _2371 = dot(_2362, PixelUniforms.shadowRows[2]);
            float3 _2372 = float3(dot(_2362, PixelUniforms.shadowRows[0]), dot(_2362, PixelUniforms.shadowRows[1]), _2371);
            float3 _2381 = floor((_2372 * ShadowUniforms.sliceScale.xyz) + ShadowUniforms.sliceOffset.xyz);
            float _2382 = _2381.x;
            bool _2388;
            if ((isunordered(_2382, 0.0) || _2382 >= 0.0))
            {
                _2388 = _2381.y < 0.0;
            }
            else
            {
                _2388 = true;
            }
            bool _2394;
            if (!_2388)
            {
                _2394 = _2381.z < 0.0;
            }
            else
            {
                _2394 = true;
            }
            bool _2399;
            if (!_2394)
            {
                _2399 = _2382 > 23.0;
            }
            else
            {
                _2399 = true;
            }
            bool _2405;
            if (!_2399)
            {
                _2405 = _2381.y > 23.0;
            }
            else
            {
                _2405 = true;
            }
            bool _2411;
            if (!_2405)
            {
                _2411 = _2381.z > 23.0;
            }
            else
            {
                _2411 = true;
            }
            if (_2411)
            {
                _2621 = 1.0;
                break;
            }
            int _2414 = int(_2382);
            int _2418 = int(_2381.y);
            int _2422 = int(_2381.z);
            int _2432 = ((PixelUniforms.shadow.y & ShadowUniforms.slicesXY[_2414].x) & ShadowUniforms.slicesXY[_2418].z) & ShadowUniforms.slicesZ[_2422].x;
            int _2440 = ((PixelUniforms.shadow.z & ShadowUniforms.slicesXY[_2414].y) & ShadowUniforms.slicesXY[_2418].w) & ShadowUniforms.slicesZ[_2422].y;
            float3 _2441 = cross(_160, _161);
            float _2442 = dot(_2441, _2441);
            float3 _2450;
            if (_2442 > 0.0)
            {
                _2450 = _2441 * (1.0 / sqrt(_2442));
            }
            else
            {
                _2450 = float3(0.0);
            }
            float3 _2456;
            if (dot(_2450, in.in_var_TEXCOORD5.xyz) > 0.0)
            {
                _2456 = -_2450;
            }
            else
            {
                _2456 = _2450;
            }
            float _2458 = dot(_2456, PixelUniforms.shadowRows[2].xyz);
            float _2467 = ((_2371 - ShadowUniforms.sun.y) * ShadowUniforms.sun.z) - ShadowUniforms.sun.w;
            float _2469;
            _2469 = 1.0;
            float _2470;
            int _2473;
            int _2475;
            int _2472 = _2440;
            int _2474 = _2432;
            for (;;)
            {
                bool _2482;
                if (_2474 == 0)
                {
                    _2482 = _2472 != 0;
                }
                else
                {
                    _2482 = true;
                }
                if (_2482)
                {
                    int _2499;
                    if (_2474 != 0)
                    {
                        _2473 = _2472;
                        _2475 = _2474 & (_2474 - 1);
                        _2499 = int(spvFindLSB(uint(_2474)));
                    }
                    else
                    {
                        _2473 = _2472 & (_2472 - 1);
                        _2475 = _2474;
                        _2499 = 32 + int(spvFindLSB(uint(_2472)));
                    }
                    float2 _2508 = (_2372.xy * ShadowUniforms.casterMap[_2499].xy) + ShadowUniforms.casterMap[_2499].zw;
                    float _2509 = _2508.x;
                    bool _2517;
                    if ((isunordered(_2509, ShadowUniforms.casterTile[_2499].x) || _2509 >= ShadowUniforms.casterTile[_2499].x))
                    {
                        _2517 = _2508.y < ShadowUniforms.casterTile[_2499].y;
                    }
                    else
                    {
                        _2517 = true;
                    }
                    bool _2523;
                    if (!_2517)
                    {
                        _2523 = _2509 > ShadowUniforms.casterTile[_2499].z;
                    }
                    else
                    {
                        _2523 = true;
                    }
                    bool _2530;
                    if (!_2523)
                    {
                        _2530 = _2508.y > ShadowUniforms.casterTile[_2499].w;
                    }
                    else
                    {
                        _2530 = true;
                    }
                    if (_2530)
                    {
                        _2470 = _2469;
                        _2469 = _2470;
                        _2472 = _2473;
                        _2474 = _2475;
                        continue;
                    }
                    float _2538 = (_2371 - ShadowUniforms.casterFade[_2499].x) * ShadowUniforms.casterFade[_2499].y;
                    bool _2543;
                    if ((isunordered(_2538, 0.0) || _2538 >= 0.0))
                    {
                        _2543 = _2538 > 1.0;
                    }
                    else
                    {
                        _2543 = true;
                    }
                    if (_2543)
                    {
                        _2470 = _2469;
                        _2469 = _2470;
                        _2472 = _2473;
                        _2474 = _2475;
                        continue;
                    }
                    float _2554 = (ShadowUniforms.casterFade[_2499].z * (1.0 - _2538)) * fast::clamp(((ShadowUniforms.casterFade[_2499].w - _2458) * 10.0) + 0.5, 0.0, 1.0);
                    if ((1.0 - _2554) >= _2469)
                    {
                        _2470 = _2469;
                        _2469 = _2470;
                        _2472 = _2473;
                        _2474 = _2475;
                        continue;
                    }
                    float2 _2559 = floor(_2508);
                    float2 _2560 = _2508 - _2559;
                    float _2562;
                    _2562 = 0.0;
                    float _2563;
                    for (int _2565 = 0; _2565 < 4; _2562 = _2563, _2565++)
                    {
                        _2563 = _2562;
                        float _2571;
                        for (int _2573 = 0; _2573 < 4; _2563 = _2571, _2573++)
                        {
                            float _2616;
                            if (texture3.read(uint2(int3(int2(_2559 + float2(float(_2573 - 1), float(_2565 - 1))), 0).xy), 0).x < _2467)
                            {
                                float _2597 = _2560.x;
                                float _2605;
                                if (_2573 == 0)
                                {
                                    _2605 = 1.0 - _2597;
                                }
                                else
                                {
                                    _2605 = (_2573 == 3) ? _2597 : 1.0;
                                }
                                float _2606 = _2560.y;
                                float _2614;
                                if (_2565 == 0)
                                {
                                    _2614 = 1.0 - _2606;
                                }
                                else
                                {
                                    _2614 = (_2565 == 3) ? _2606 : 1.0;
                                }
                                _2616 = _2605 * _2614;
                            }
                            else
                            {
                                _2616 = 0.0;
                            }
                            _2571 = _2563 + _2616;
                        }
                    }
                    _2470 = precise::min(_2469, 1.0 - (_2554 * (_2562 * 0.111111111938953399658203125)));
                    _2469 = _2470;
                    _2472 = _2473;
                    _2474 = _2475;
                    continue;
                }
                else
                {
                    break;
                }
            }
            _2621 = _2469;
            break;
        } while(false);
        float3 _2623 = _2308.xyz * _2621;
        _2625 = float4(_2623.x, _2623.y, _2623.z, _2308.w);
        _2626 = _2621;
    }
    else
    {
        _2625 = _2308;
        _2626 = 1.0;
    }
    bool _2635;
    if ((isunordered(PixelUniforms.water.x, 0.0) || PixelUniforms.water.x <= 0.0))
    {
        _2635 = PixelUniforms.waterFlags.w != 0;
    }
    else
    {
        _2635 = true;
    }
    float2 _3275;
    if (_2635)
    {
        uint _2661;
        uint _2662;
        if (_840)
        {
            uint2 _2658 = uint2(texture0.get_width(), texture0.get_height());
            _2661 = _2658.y;
            _2662 = _2658.x;
        }
        else
        {
            uint _2654;
            uint _2655;
            if (_1323)
            {
                uint2 _2651 = uint2(texture1.get_width(), texture1.get_height());
                _2654 = _2651.y;
                _2655 = _2651.x;
            }
            else
            {
                uint2 _2646 = uint2(texture2.get_width(), texture2.get_height());
                _2654 = _2646.y;
                _2655 = _2646.x;
            }
            _2661 = _2654;
            _2662 = _2655;
        }
        bool _2700;
        float2 _2667 = float2(1.0) / precise::max(float2(float(_2662), float(_2661)), float2(1.0));
        float4 _2867;
        do
        {
            bool _2675;
            if (_809)
            {
                _2675 = _806 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2675 = false;
            }
            float2 _2686;
            if (_2675)
            {
                _2686 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
            }
            else
            {
                _2686 = float2(0.0);
            }
            float2 _2695;
            float4 _2847;
            do
            {
                _2695 = _150[PixelUniforms.waterFlags.x].xy / float2((_150[PixelUniforms.waterFlags.x].w != 0.0) ? _150[PixelUniforms.waterFlags.x].w : 1.0);
                float2 _2696 = _2695 + (_803 + _2686);
                _2700 = (_869 & (1 << (PixelUniforms.waterFlags.x & 31))) != 0;
                if (_2700)
                {
                    uint _2726;
                    uint _2727;
                    if (_840)
                    {
                        uint2 _2723 = uint2(texture0.get_width(), texture0.get_height());
                        _2726 = _2723.y;
                        _2727 = _2723.x;
                    }
                    else
                    {
                        uint _2719;
                        uint _2720;
                        if (_1323)
                        {
                            uint2 _2716 = uint2(texture1.get_width(), texture1.get_height());
                            _2719 = _2716.y;
                            _2720 = _2716.x;
                        }
                        else
                        {
                            uint2 _2711 = uint2(texture2.get_width(), texture2.get_height());
                            _2719 = _2711.y;
                            _2720 = _2711.x;
                        }
                        _2726 = _2719;
                        _2727 = _2720;
                    }
                    float2 _2730 = float2(float(_2727), float(_2726));
                    float2 _2732 = (_2696 * _2730) - float2(0.5);
                    float2 _2733 = fract(_2732);
                    float2 _2734 = _2732 - _2733;
                    float2 _2735 = _2733 * _2733;
                    float2 _2736 = _2735 * _2733;
                    float2 _2737 = _2733 * 3.0;
                    float2 _2739 = _2735 * 3.0;
                    float2 _2745 = _2736 * 3.0;
                    float2 _2747 = ((float2(4.0) - (_2735 * 6.0)) + _2745) * float2(0.16666667163372039794921875);
                    float2 _2752 = _2736 * float2(0.16666667163372039794921875);
                    float2 _2753 = ((((float2(1.0) - _2737) + _2739) - _2736) * float2(0.16666667163372039794921875)) + _2747;
                    float2 _2754 = ((((float2(1.0) + _2737) + _2739) - _2745) * float2(0.16666667163372039794921875)) + _2752;
                    float2 _2758 = ((_2734 - float2(0.5)) + (_2747 / _2753)) / _2730;
                    float2 _2762 = ((_2734 + float2(1.5)) + (_2752 / _2754)) / _2730;
                    float4 _2777;
                    do
                    {
                        if (_840)
                        {
                            _2777 = texture0.sample(texture0Smplr, _2758);
                            break;
                        }
                        if (_1323)
                        {
                            _2777 = texture1.sample(texture1Smplr, _2758);
                            break;
                        }
                        _2777 = texture2.sample(texture2Smplr, _2758);
                        break;
                    } while(false);
                    float _2778 = _2753.x;
                    float2 _2781 = float2(_2762.x, _2758.y);
                    float4 _2794;
                    do
                    {
                        if (_840)
                        {
                            _2794 = texture0.sample(texture0Smplr, _2781);
                            break;
                        }
                        if (_1323)
                        {
                            _2794 = texture1.sample(texture1Smplr, _2781);
                            break;
                        }
                        _2794 = texture2.sample(texture2Smplr, _2781);
                        break;
                    } while(false);
                    float _2795 = _2754.x;
                    float2 _2801 = float2(_2758.x, _2762.y);
                    float4 _2814;
                    do
                    {
                        if (_840)
                        {
                            _2814 = texture0.sample(texture0Smplr, _2801);
                            break;
                        }
                        if (_1323)
                        {
                            _2814 = texture1.sample(texture1Smplr, _2801);
                            break;
                        }
                        _2814 = texture2.sample(texture2Smplr, _2801);
                        break;
                    } while(false);
                    float4 _2828;
                    do
                    {
                        if (_840)
                        {
                            _2828 = texture0.sample(texture0Smplr, _2762);
                            break;
                        }
                        if (_1323)
                        {
                            _2828 = texture1.sample(texture1Smplr, _2762);
                            break;
                        }
                        _2828 = texture2.sample(texture2Smplr, _2762);
                        break;
                    } while(false);
                    _2847 = (((_2777 * _2778) + (_2794 * _2795)) * _2753.y) + (((_2814 * _2778) + (_2828 * _2795)) * _2754.y);
                    break;
                }
                float4 _2846;
                do
                {
                    if (_840)
                    {
                        _2846 = texture0.sample(texture0Smplr, _2696);
                        break;
                    }
                    if (_1323)
                    {
                        _2846 = texture1.sample(texture1Smplr, _2696);
                        break;
                    }
                    _2846 = texture2.sample(texture2Smplr, _2696);
                    break;
                } while(false);
                _2847 = _2846;
                break;
            } while(false);
            bool _2851;
            if (_809)
            {
                _2851 = _806 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2851 = false;
            }
            if (_2851)
            {
                _2867 = mix(_2847, texture4.sample(texture4Smplr, ((_2695 + _803) + (PixelUniforms.waterDrift.xy * (1.0 - PixelUniforms.waterFrame.x)))), float4(PixelUniforms.waterFrame.x));
                break;
            }
            _2867 = _2847;
            break;
        } while(false);
        float _2869 = dot(_2867.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625));
        float2 _2874 = _803 + float2(2.0 * _2667.x, 0.0);
        float4 _3068;
        do
        {
            bool _2880;
            if (_809)
            {
                _2880 = _806 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2880 = false;
            }
            float2 _2891;
            if (_2880)
            {
                _2891 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
            }
            else
            {
                _2891 = float2(0.0);
            }
            float2 _2900;
            float4 _3048;
            do
            {
                _2900 = _150[PixelUniforms.waterFlags.x].xy / float2((_150[PixelUniforms.waterFlags.x].w != 0.0) ? _150[PixelUniforms.waterFlags.x].w : 1.0);
                float2 _2901 = _2900 + (_2874 + _2891);
                if (_2700)
                {
                    uint _2927;
                    uint _2928;
                    if (_840)
                    {
                        uint2 _2924 = uint2(texture0.get_width(), texture0.get_height());
                        _2927 = _2924.y;
                        _2928 = _2924.x;
                    }
                    else
                    {
                        uint _2920;
                        uint _2921;
                        if (_1323)
                        {
                            uint2 _2917 = uint2(texture1.get_width(), texture1.get_height());
                            _2920 = _2917.y;
                            _2921 = _2917.x;
                        }
                        else
                        {
                            uint2 _2912 = uint2(texture2.get_width(), texture2.get_height());
                            _2920 = _2912.y;
                            _2921 = _2912.x;
                        }
                        _2927 = _2920;
                        _2928 = _2921;
                    }
                    float2 _2931 = float2(float(_2928), float(_2927));
                    float2 _2933 = (_2901 * _2931) - float2(0.5);
                    float2 _2934 = fract(_2933);
                    float2 _2935 = _2933 - _2934;
                    float2 _2936 = _2934 * _2934;
                    float2 _2937 = _2936 * _2934;
                    float2 _2938 = _2934 * 3.0;
                    float2 _2940 = _2936 * 3.0;
                    float2 _2946 = _2937 * 3.0;
                    float2 _2948 = ((float2(4.0) - (_2936 * 6.0)) + _2946) * float2(0.16666667163372039794921875);
                    float2 _2953 = _2937 * float2(0.16666667163372039794921875);
                    float2 _2954 = ((((float2(1.0) - _2938) + _2940) - _2937) * float2(0.16666667163372039794921875)) + _2948;
                    float2 _2955 = ((((float2(1.0) + _2938) + _2940) - _2946) * float2(0.16666667163372039794921875)) + _2953;
                    float2 _2959 = ((_2935 - float2(0.5)) + (_2948 / _2954)) / _2931;
                    float2 _2963 = ((_2935 + float2(1.5)) + (_2953 / _2955)) / _2931;
                    float4 _2978;
                    do
                    {
                        if (_840)
                        {
                            _2978 = texture0.sample(texture0Smplr, _2959);
                            break;
                        }
                        if (_1323)
                        {
                            _2978 = texture1.sample(texture1Smplr, _2959);
                            break;
                        }
                        _2978 = texture2.sample(texture2Smplr, _2959);
                        break;
                    } while(false);
                    float _2979 = _2954.x;
                    float2 _2982 = float2(_2963.x, _2959.y);
                    float4 _2995;
                    do
                    {
                        if (_840)
                        {
                            _2995 = texture0.sample(texture0Smplr, _2982);
                            break;
                        }
                        if (_1323)
                        {
                            _2995 = texture1.sample(texture1Smplr, _2982);
                            break;
                        }
                        _2995 = texture2.sample(texture2Smplr, _2982);
                        break;
                    } while(false);
                    float _2996 = _2955.x;
                    float2 _3002 = float2(_2959.x, _2963.y);
                    float4 _3015;
                    do
                    {
                        if (_840)
                        {
                            _3015 = texture0.sample(texture0Smplr, _3002);
                            break;
                        }
                        if (_1323)
                        {
                            _3015 = texture1.sample(texture1Smplr, _3002);
                            break;
                        }
                        _3015 = texture2.sample(texture2Smplr, _3002);
                        break;
                    } while(false);
                    float4 _3029;
                    do
                    {
                        if (_840)
                        {
                            _3029 = texture0.sample(texture0Smplr, _2963);
                            break;
                        }
                        if (_1323)
                        {
                            _3029 = texture1.sample(texture1Smplr, _2963);
                            break;
                        }
                        _3029 = texture2.sample(texture2Smplr, _2963);
                        break;
                    } while(false);
                    _3048 = (((_2978 * _2979) + (_2995 * _2996)) * _2954.y) + (((_3015 * _2979) + (_3029 * _2996)) * _2955.y);
                    break;
                }
                float4 _3047;
                do
                {
                    if (_840)
                    {
                        _3047 = texture0.sample(texture0Smplr, _2901);
                        break;
                    }
                    if (_1323)
                    {
                        _3047 = texture1.sample(texture1Smplr, _2901);
                        break;
                    }
                    _3047 = texture2.sample(texture2Smplr, _2901);
                    break;
                } while(false);
                _3048 = _3047;
                break;
            } while(false);
            bool _3052;
            if (_809)
            {
                _3052 = _806 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _3052 = false;
            }
            if (_3052)
            {
                _3068 = mix(_3048, texture4.sample(texture4Smplr, ((_2900 + _2874) + (PixelUniforms.waterDrift.xy * (1.0 - PixelUniforms.waterFrame.x)))), float4(PixelUniforms.waterFrame.x));
                break;
            }
            _3068 = _3048;
            break;
        } while(false);
        float2 _3075 = _803 + float2(0.0, 2.0 * _2667.y);
        float4 _3269;
        do
        {
            bool _3081;
            if (_809)
            {
                _3081 = _806 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _3081 = false;
            }
            float2 _3092;
            if (_3081)
            {
                _3092 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
            }
            else
            {
                _3092 = float2(0.0);
            }
            float2 _3101;
            float4 _3249;
            do
            {
                _3101 = _150[PixelUniforms.waterFlags.x].xy / float2((_150[PixelUniforms.waterFlags.x].w != 0.0) ? _150[PixelUniforms.waterFlags.x].w : 1.0);
                float2 _3102 = _3101 + (_3075 + _3092);
                if (_2700)
                {
                    uint _3128;
                    uint _3129;
                    if (_840)
                    {
                        uint2 _3125 = uint2(texture0.get_width(), texture0.get_height());
                        _3128 = _3125.y;
                        _3129 = _3125.x;
                    }
                    else
                    {
                        uint _3121;
                        uint _3122;
                        if (_1323)
                        {
                            uint2 _3118 = uint2(texture1.get_width(), texture1.get_height());
                            _3121 = _3118.y;
                            _3122 = _3118.x;
                        }
                        else
                        {
                            uint2 _3113 = uint2(texture2.get_width(), texture2.get_height());
                            _3121 = _3113.y;
                            _3122 = _3113.x;
                        }
                        _3128 = _3121;
                        _3129 = _3122;
                    }
                    float2 _3132 = float2(float(_3129), float(_3128));
                    float2 _3134 = (_3102 * _3132) - float2(0.5);
                    float2 _3135 = fract(_3134);
                    float2 _3136 = _3134 - _3135;
                    float2 _3137 = _3135 * _3135;
                    float2 _3138 = _3137 * _3135;
                    float2 _3139 = _3135 * 3.0;
                    float2 _3141 = _3137 * 3.0;
                    float2 _3147 = _3138 * 3.0;
                    float2 _3149 = ((float2(4.0) - (_3137 * 6.0)) + _3147) * float2(0.16666667163372039794921875);
                    float2 _3154 = _3138 * float2(0.16666667163372039794921875);
                    float2 _3155 = ((((float2(1.0) - _3139) + _3141) - _3138) * float2(0.16666667163372039794921875)) + _3149;
                    float2 _3156 = ((((float2(1.0) + _3139) + _3141) - _3147) * float2(0.16666667163372039794921875)) + _3154;
                    float2 _3160 = ((_3136 - float2(0.5)) + (_3149 / _3155)) / _3132;
                    float2 _3164 = ((_3136 + float2(1.5)) + (_3154 / _3156)) / _3132;
                    float4 _3179;
                    do
                    {
                        if (_840)
                        {
                            _3179 = texture0.sample(texture0Smplr, _3160);
                            break;
                        }
                        if (_1323)
                        {
                            _3179 = texture1.sample(texture1Smplr, _3160);
                            break;
                        }
                        _3179 = texture2.sample(texture2Smplr, _3160);
                        break;
                    } while(false);
                    float _3180 = _3155.x;
                    float2 _3183 = float2(_3164.x, _3160.y);
                    float4 _3196;
                    do
                    {
                        if (_840)
                        {
                            _3196 = texture0.sample(texture0Smplr, _3183);
                            break;
                        }
                        if (_1323)
                        {
                            _3196 = texture1.sample(texture1Smplr, _3183);
                            break;
                        }
                        _3196 = texture2.sample(texture2Smplr, _3183);
                        break;
                    } while(false);
                    float _3197 = _3156.x;
                    float2 _3203 = float2(_3160.x, _3164.y);
                    float4 _3216;
                    do
                    {
                        if (_840)
                        {
                            _3216 = texture0.sample(texture0Smplr, _3203);
                            break;
                        }
                        if (_1323)
                        {
                            _3216 = texture1.sample(texture1Smplr, _3203);
                            break;
                        }
                        _3216 = texture2.sample(texture2Smplr, _3203);
                        break;
                    } while(false);
                    float4 _3230;
                    do
                    {
                        if (_840)
                        {
                            _3230 = texture0.sample(texture0Smplr, _3164);
                            break;
                        }
                        if (_1323)
                        {
                            _3230 = texture1.sample(texture1Smplr, _3164);
                            break;
                        }
                        _3230 = texture2.sample(texture2Smplr, _3164);
                        break;
                    } while(false);
                    _3249 = (((_3179 * _3180) + (_3196 * _3197)) * _3155.y) + (((_3216 * _3180) + (_3230 * _3197)) * _3156.y);
                    break;
                }
                float4 _3248;
                do
                {
                    if (_840)
                    {
                        _3248 = texture0.sample(texture0Smplr, _3102);
                        break;
                    }
                    if (_1323)
                    {
                        _3248 = texture1.sample(texture1Smplr, _3102);
                        break;
                    }
                    _3248 = texture2.sample(texture2Smplr, _3102);
                    break;
                } while(false);
                _3249 = _3248;
                break;
            } while(false);
            bool _3253;
            if (_809)
            {
                _3253 = _806 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _3253 = false;
            }
            if (_3253)
            {
                _3269 = mix(_3249, texture4.sample(texture4Smplr, ((_3101 + _3075) + (PixelUniforms.waterDrift.xy * (1.0 - PixelUniforms.waterFrame.x)))), float4(PixelUniforms.waterFrame.x));
                break;
            }
            _3269 = _3249;
            break;
        } while(false);
        _3275 = float2(dot(_3068.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)) - _2869, dot(_3269.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)) - _2869);
    }
    else
    {
        _3275 = float2(0.0);
    }
    float4 _3392;
    if (PixelUniforms.waterFlags.w != 0)
    {
        float2 _3288 = _150[PixelUniforms.waterFlags.x].xy / float2((_150[PixelUniforms.waterFlags.x].w != 0.0) ? _150[PixelUniforms.waterFlags.x].w : 1.0);
        float2 _3289 = dfdx(_3288);
        float2 _3290 = dfdy(_3288);
        float3 _3294 = cross(_161, PixelUniforms.waterUp.xyz);
        float3 _3295 = cross(PixelUniforms.waterUp.xyz, _160);
        float _3296 = dot(_160, _3294);
        float3 _3354;
        if (abs(_3296) > 9.9999999600419720025001879548654e-13)
        {
            float3 _3306 = float3(_3296);
            uint _3337;
            uint _3338;
            if (_840)
            {
                uint2 _3334 = uint2(texture0.get_width(), texture0.get_height());
                _3337 = _3334.y;
                _3338 = _3334.x;
            }
            else
            {
                uint _3330;
                uint _3331;
                if (_1323)
                {
                    uint2 _3327 = uint2(texture1.get_width(), texture1.get_height());
                    _3330 = _3327.y;
                    _3331 = _3327.x;
                }
                else
                {
                    uint2 _3322 = uint2(texture2.get_width(), texture2.get_height());
                    _3330 = _3322.y;
                    _3331 = _3322.x;
                }
                _3337 = _3330;
                _3338 = _3331;
            }
            float2 _3345 = _3275 / ((float2(1.0) / precise::max(float2(float(_3338), float(_3337)), float2(1.0))) * 2.0);
            _3354 = (((((_3294 * _3289.x) + (_3295 * _3290.x)) / _3306) * _3345.x) + ((((_3294 * _3289.y) + (_3295 * _3290.y)) / _3306) * _3345.y)) * PixelUniforms.waterWave.z;
        }
        else
        {
            _3354 = float3(0.0);
        }
        float3 _3356 = fast::normalize(PixelUniforms.waterUp.xyz - _3354);
        float3 _3358 = fast::normalize(-in.in_var_TEXCOORD5.xyz);
        float3 _3363 = fast::normalize(PixelUniforms.waterSun.xyz + _3358);
        float3 _3390 = fast::clamp(_2625.xyz + (PixelUniforms.waterSunColor.xyz * ((((powr(fast::clamp(dot(_3356, _3363), 0.0, 1.0), PixelUniforms.waterWave.w) * (0.0199999995529651641845703125 + (0.980000019073486328125 * powr(1.0 - fast::clamp(dot(_3363, _3358), 0.0, 1.0), 5.0)))) * fast::clamp(dot(_3356, PixelUniforms.waterSun.xyz) * 4.0, 0.0, 1.0)) * PixelUniforms.waterSun.w) * _2626)), float3(0.0), float3(1.0));
        _3392 = float4(_3390.x, _3390.y, _3390.z, _2625.w);
    }
    else
    {
        _3392 = _2625;
    }
    float4 _3408;
    if (PixelUniforms.pixelFlags.x != 0)
    {
        float3 _3406 = mix(PixelUniforms.fogColor.xyz, _3392.xyz, float3(fast::clamp(in.in_var_TEXCOORD1.w, 0.0, 1.0)));
        _3408 = float4(_3406.x, _3406.y, _3406.z, _3392.w);
    }
    else
    {
        _3408 = _3392;
    }
    float4 _3472;
    if (PixelUniforms.water.x > 0.0)
    {
        float4 _3426 = texture2.sample(texture2Smplr, ((gl_FragCoord.xy * PixelUniforms.water.yz) + (_3275 * (PixelUniforms.water.w / precise::max(in.in_var_TEXCOORD5.z, 1.0)))));
        float3 _3427 = _3426.xyz;
        float _3440 = (0.0199999995529651641845703125 + (0.980000019073486328125 * powr(1.0 - fast::clamp(abs(dot(PixelUniforms.waterPlane.xyz, fast::normalize(-in.in_var_TEXCOORD5.xyz))), 0.0, 1.0), 5.0))) * PixelUniforms.water.x;
        float4 _3471;
        if (PixelUniforms.waterFlags.y != 0)
        {
            float _3454 = (_3408.w + _3440) - (_3408.w * _3440);
            float3 _3468;
            if (_3454 > 0.0)
            {
                _3468 = ((_3408.xyz * (_3408.w * (1.0 - _3440))) + (_3427 * _3440)) / float3(_3454);
            }
            else
            {
                _3468 = _3408.xyz;
            }
            float4 _3469 = float4(_3468.x, _3468.y, _3468.z, _3408.w);
            _3469.w = _3454;
            _3471 = _3469;
        }
        else
        {
            float3 _3449 = mix(_3408.xyz, _3427, float3(_3440));
            _3471 = float4(_3449.x, _3449.y, _3449.z, _3408.w);
        }
        _3472 = _3471;
    }
    else
    {
        _3472 = _3408;
    }
    float4 _3530;
    if (PixelUniforms.coverage.z != 0)
    {
        float _3502 = fast::clamp(((PixelUniforms.soft.y / (texture3.read(uint2(int3(int2(gl_FragCoord.xy), 0).xy), 0).x - PixelUniforms.soft.x)) - (PixelUniforms.soft.y / (gl_FragCoord.z - PixelUniforms.soft.x))) * PixelUniforms.soft.z, 0.0, 1.0);
        float4 _3529;
        if (PixelUniforms.coverage.z == 1)
        {
            float4 _3528 = _3472;
            _3528.w = _3472.w * _3502;
            _3529 = _3528;
        }
        else
        {
            float4 _3525;
            if (PixelUniforms.coverage.z == 2)
            {
                _3525 = _3472 * _3502;
            }
            else
            {
                float4 _3523;
                if (PixelUniforms.coverage.z == 3)
                {
                    float3 _3521 = mix(float3(1.0), _3472.xyz, float3(_3502));
                    _3523 = float4(_3521.x, _3521.y, _3521.z, _3472.w);
                }
                else
                {
                    float3 _3517 = mix(float3(0.5), _3472.xyz, float3(_3502));
                    _3523 = float4(_3517.x, _3517.y, _3517.z, _3472.w);
                }
                _3525 = _3523;
            }
            _3529 = _3525;
        }
        _3530 = _3529;
    }
    else
    {
        _3530 = _3472;
    }
    out.out_var_SV_Target = _3530;
    return out;
}

