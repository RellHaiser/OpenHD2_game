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

constant float _134 = {};
constant float _136 = {};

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
    float3 _149 = dfdx(in.in_var_TEXCOORD5.xyz);
    float3 _150 = dfdy(in.in_var_TEXCOORD5.xyz);
    float4 _427;
    float3 _428;
    if (PixelUniforms.coverage.w != 0)
    {
        float3 _167;
        if (dot(in.in_var_TEXCOORD6.xyz, in.in_var_TEXCOORD6.xyz) > 0.0)
        {
            _167 = fast::normalize(in.in_var_TEXCOORD6.xyz) * in.in_var_TEXCOORD6.w;
        }
        else
        {
            _167 = float3(0.0);
        }
        float4 _173 = float4(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD5.w);
        float4 _198;
        do
        {
            bool _187;
            if (LightingUniforms.lighting.materialSource.x == 1)
            {
                _187 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
            }
            else
            {
                _187 = false;
            }
            if (_187)
            {
                _198 = in.in_var_TEXCOORD0;
                break;
            }
            bool _195;
            if (LightingUniforms.lighting.materialSource.x == 2)
            {
                _195 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
            }
            else
            {
                _195 = false;
            }
            if (_195)
            {
                _198 = _173;
                break;
            }
            _198 = LightingUniforms.lighting.materialDiffuse;
            break;
        } while(false);
        float4 _221;
        do
        {
            bool _210;
            if (LightingUniforms.lighting.materialSource.y == 1)
            {
                _210 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
            }
            else
            {
                _210 = false;
            }
            if (_210)
            {
                _221 = in.in_var_TEXCOORD0;
                break;
            }
            bool _218;
            if (LightingUniforms.lighting.materialSource.y == 2)
            {
                _218 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
            }
            else
            {
                _218 = false;
            }
            if (_218)
            {
                _221 = _173;
                break;
            }
            _221 = LightingUniforms.lighting.materialSpecular;
            break;
        } while(false);
        float4 _244;
        do
        {
            bool _233;
            if (LightingUniforms.lighting.materialSource.z == 1)
            {
                _233 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
            }
            else
            {
                _233 = false;
            }
            if (_233)
            {
                _244 = in.in_var_TEXCOORD0;
                break;
            }
            bool _241;
            if (LightingUniforms.lighting.materialSource.z == 2)
            {
                _241 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
            }
            else
            {
                _241 = false;
            }
            if (_241)
            {
                _244 = _173;
                break;
            }
            _244 = LightingUniforms.lighting.materialAmbient;
            break;
        } while(false);
        float4 _267;
        do
        {
            bool _256;
            if (LightingUniforms.lighting.materialSource.w == 1)
            {
                _256 = (LightingUniforms.lighting.lightCount.y & 2) != 0;
            }
            else
            {
                _256 = false;
            }
            if (_256)
            {
                _267 = in.in_var_TEXCOORD0;
                break;
            }
            bool _264;
            if (LightingUniforms.lighting.materialSource.w == 2)
            {
                _264 = (LightingUniforms.lighting.lightCount.y & 4) != 0;
            }
            else
            {
                _264 = false;
            }
            if (_264)
            {
                _267 = _173;
                break;
            }
            _267 = LightingUniforms.lighting.materialEmissive;
            break;
        } while(false);
        float3 _272;
        float3 _275;
        float3 _277;
        _272 = float3(0.0);
        _275 = float3(0.0);
        _277 = LightingUniforms.lighting.globalAmbient.xyz;
        float3 _278;
        float3 _273;
        float3 _276;
        for (int _279 = 0; _279 < LightingUniforms.lighting.lightCount.x; _272 = _273, _275 = _276, _277 = _278, _279++)
        {
            int _301 = int(LightingUniforms.lighting.lights[_279].att2_cosTheta_cosPhi_type.w);
            float3 _360;
            float _361;
            if (_301 == 3)
            {
                _360 = -LightingUniforms.lighting.lights[_279].direction.xyz;
                _361 = 1.0;
            }
            else
            {
                float3 _307 = LightingUniforms.lighting.lights[_279].position.xyz - in.in_var_TEXCOORD5.xyz;
                float _308 = length(_307);
                float3 _311 = _307 / float3(precise::max(_308, 9.9999996826552253889678874634872e-21));
                float _331;
                if (_308 > LightingUniforms.lighting.lights[_279].range_falloff_att0_att1.x)
                {
                    _331 = 0.0;
                }
                else
                {
                    float _324 = (LightingUniforms.lighting.lights[_279].range_falloff_att0_att1.z + (LightingUniforms.lighting.lights[_279].range_falloff_att0_att1.w * _308)) + ((LightingUniforms.lighting.lights[_279].att2_cosTheta_cosPhi_type.x * _308) * _308);
                    float _330;
                    if (_324 > 0.0)
                    {
                        _330 = 1.0 / _324;
                    }
                    else
                    {
                        _330 = 1.0;
                    }
                    _331 = _330;
                }
                float _357;
                if (_301 == 2)
                {
                    float _337 = dot(-_311, LightingUniforms.lighting.lights[_279].direction.xyz);
                    float _355;
                    if (_337 > LightingUniforms.lighting.lights[_279].att2_cosTheta_cosPhi_type.y)
                    {
                        _355 = 1.0;
                    }
                    else
                    {
                        float _354;
                        if (_337 <= LightingUniforms.lighting.lights[_279].att2_cosTheta_cosPhi_type.z)
                        {
                            _354 = 0.0;
                        }
                        else
                        {
                            _354 = powr(fast::clamp((_337 - LightingUniforms.lighting.lights[_279].att2_cosTheta_cosPhi_type.z) / (LightingUniforms.lighting.lights[_279].att2_cosTheta_cosPhi_type.y - LightingUniforms.lighting.lights[_279].att2_cosTheta_cosPhi_type.z), 0.0, 1.0), LightingUniforms.lighting.lights[_279].range_falloff_att0_att1.y);
                        }
                        _355 = _354;
                    }
                    _357 = _331 * _355;
                }
                else
                {
                    _357 = _331;
                }
                _360 = _311;
                _361 = _357;
            }
            _278 = _277 + (LightingUniforms.lighting.lights[_279].ambient.xyz * _361);
            float _364 = dot(_167, _360);
            if (_364 > 0.0)
            {
                float3 _404;
                if ((LightingUniforms.lighting.lightCount.y & 32) != 0)
                {
                    float3 _383;
                    if ((LightingUniforms.lighting.lightCount.y & 16) != 0)
                    {
                        _383 = fast::normalize(-in.in_var_TEXCOORD5.xyz);
                    }
                    else
                    {
                        _383 = float3(0.0, 0.0, -1.0);
                    }
                    float _386 = dot(_167, fast::normalize(_383 + _360));
                    bool _393;
                    if (_386 > 0.0)
                    {
                        _393 = LightingUniforms.lighting.materialPower.x > 0.0;
                    }
                    else
                    {
                        _393 = false;
                    }
                    float3 _403;
                    if (_393)
                    {
                        _403 = _272 + (LightingUniforms.lighting.lights[_279].specular.xyz * (powr(_386, LightingUniforms.lighting.materialPower.x) * _361));
                    }
                    else
                    {
                        _403 = _272;
                    }
                    _404 = _403;
                }
                else
                {
                    _404 = _272;
                }
                _273 = _404;
                _276 = _275 + (LightingUniforms.lighting.lights[_279].diffuse.xyz * (_364 * _361));
            }
            else
            {
                _273 = _272;
                _276 = _275;
            }
        }
        _427 = float4(fast::clamp(((_244.xyz * _277) + (_198.xyz * _275)) + _267.xyz, float3(0.0), float3(1.0)), fast::clamp(_198.w, 0.0, 1.0));
        _428 = float4(fast::clamp(_221.xyz * _272, float3(0.0), float3(1.0)), 0.0).xyz;
    }
    else
    {
        _427 = in.in_var_TEXCOORD0;
        _428 = in.in_var_TEXCOORD1.xyz;
    }
    float4 _432 = float4(_428, 1.0);
    spvUnsafeArray<float4, 3> _139;
    _139[0] = in.in_var_TEXCOORD2;
    _139[1] = in.in_var_TEXCOORD3;
    _139[2] = in.in_var_TEXCOORD4;
    float2 _554;
    if (PixelUniforms.waterFlags.z != 0)
    {
        bool _443 = PixelUniforms.waterFlags.x == 0;
        uint _468;
        uint _469;
        if (_443)
        {
            uint2 _465 = uint2(texture0.get_width(), texture0.get_height());
            _468 = _465.y;
            _469 = _465.x;
        }
        else
        {
            uint _461;
            uint _462;
            if (PixelUniforms.waterFlags.x == 1)
            {
                uint2 _458 = uint2(texture1.get_width(), texture1.get_height());
                _461 = _458.y;
                _462 = _458.x;
            }
            else
            {
                uint2 _453 = uint2(texture2.get_width(), texture2.get_height());
                _461 = _453.y;
                _462 = _453.x;
            }
            _468 = _461;
            _469 = _462;
        }
        float2 _474 = float2(1.0) / precise::max(float2(float(_469), float(_468)), float2(1.0));
        float2 _489 = ((_139[PixelUniforms.waterFlags.x].xy / float2((_139[PixelUniforms.waterFlags.x].w != 0.0) ? _139[PixelUniforms.waterFlags.x].w : 1.0)) * PixelUniforms.waterWave.x) + PixelUniforms.waterMotion.zw;
        float4 _503;
        do
        {
            if (_443)
            {
                _503 = texture0.sample(texture0Smplr, _489);
                break;
            }
            if (PixelUniforms.waterFlags.x == 1)
            {
                _503 = texture1.sample(texture1Smplr, _489);
                break;
            }
            _503 = texture2.sample(texture2Smplr, _489);
            break;
        } while(false);
        float _505 = dot(_503.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625));
        float2 _509 = _489 + float2(2.0 * _474.x, 0.0);
        float4 _523;
        do
        {
            if (_443)
            {
                _523 = texture0.sample(texture0Smplr, _509);
                break;
            }
            if (PixelUniforms.waterFlags.x == 1)
            {
                _523 = texture1.sample(texture1Smplr, _509);
                break;
            }
            _523 = texture2.sample(texture2Smplr, _509);
            break;
        } while(false);
        float2 _529 = _489 + float2(0.0, 2.0 * _474.y);
        float4 _543;
        do
        {
            if (_443)
            {
                _543 = texture0.sample(texture0Smplr, _529);
                break;
            }
            if (PixelUniforms.waterFlags.x == 1)
            {
                _543 = texture1.sample(texture1Smplr, _529);
                break;
            }
            _543 = texture2.sample(texture2Smplr, _529);
            break;
        } while(false);
        _554 = PixelUniforms.waterMotion.xy + (float2(dot(_523.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)) - _505, dot(_543.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)) - _505) * PixelUniforms.waterWave.y);
    }
    else
    {
        _554 = float2(0.0);
    }
    int _557 = int(PixelUniforms.waterFrame.y);
    bool _560 = PixelUniforms.waterFrame.z != 0.0;
    float4 _585;
    if (_560)
    {
        _585 = texture4.sample(texture4Smplr, (((_139[_557].xy / float2((_139[_557].w != 0.0) ? _139[_557].w : 1.0)) + select(float2(0.0), _554, bool2(_557 == PixelUniforms.waterFlags.x))) + (PixelUniforms.waterDrift.xy * (1.0 - PixelUniforms.waterFrame.x))));
    }
    else
    {
        _585 = float4(0.0);
    }
    bool _591 = 0 == PixelUniforms.waterFlags.x;
    bool _597;
    if (_560)
    {
        _597 = _557 == 0;
    }
    else
    {
        _597 = false;
    }
    float2 _608;
    if (_597)
    {
        _608 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
    }
    else
    {
        _608 = float2(0.0);
    }
    int _620;
    float4 _694;
    do
    {
        float2 _618 = (_139[0].xy / float2((_139[0].w != 0.0) ? _139[0].w : 1.0)) + (select(float2(0.0), _554, bool2(_591)) + _608);
        _620 = PixelUniforms.coverage.y;
        if ((_620 & 1) != 0)
        {
            uint2 _627 = uint2(texture0.get_width(), texture0.get_height());
            float2 _632 = float2(float(_627.x), float(_627.y));
            float2 _634 = (_618 * _632) - float2(0.5);
            float2 _635 = fract(_634);
            float2 _636 = _634 - _635;
            float2 _637 = _635 * _635;
            float2 _638 = _637 * _635;
            float2 _639 = _635 * 3.0;
            float2 _641 = _637 * 3.0;
            float2 _647 = _638 * 3.0;
            float2 _649 = ((float2(4.0) - (_637 * 6.0)) + _647) * float2(0.16666667163372039794921875);
            float2 _654 = _638 * float2(0.16666667163372039794921875);
            float2 _655 = ((((float2(1.0) - _639) + _641) - _638) * float2(0.16666667163372039794921875)) + _649;
            float2 _656 = ((((float2(1.0) + _639) + _641) - _647) * float2(0.16666667163372039794921875)) + _654;
            float2 _660 = ((_636 - float2(0.5)) + (_649 / _655)) / _632;
            float2 _664 = ((_636 + float2(1.5)) + (_654 / _656)) / _632;
            float _669 = _655.x;
            float _675 = _656.x;
            _694 = (((texture0.sample(texture0Smplr, _660) * _669) + (texture0.sample(texture0Smplr, float2(_664.x, _660.y)) * _675)) * _655.y) + (((texture0.sample(texture0Smplr, float2(_660.x, _664.y)) * _669) + (texture0.sample(texture0Smplr, _664) * _675)) * _656.y);
            break;
        }
        _694 = texture0.sample(texture0Smplr, _618);
        break;
    } while(false);
    bool _698;
    if (_560)
    {
        _698 = 0 == _557;
    }
    else
    {
        _698 = false;
    }
    float4 _705;
    if (_698)
    {
        _705 = mix(_694, _585, float4(PixelUniforms.waterFrame.x));
    }
    else
    {
        _705 = _694;
    }
    int _707 = PixelUniforms.colorStage[0].y & 15;
    bool _714;
    if (_707 != 2)
    {
        _714 = (PixelUniforms.colorStage[0].z & 15) == 2;
    }
    else
    {
        _714 = true;
    }
    bool _732;
    if (!_714)
    {
        bool _731;
        if (PixelUniforms.alphaStage[0].x != 1)
        {
            bool _730;
            if ((PixelUniforms.alphaStage[0].y & 15) != 2)
            {
                _730 = (PixelUniforms.alphaStage[0].z & 15) == 2;
            }
            else
            {
                _730 = true;
            }
            _731 = _730;
        }
        else
        {
            _731 = false;
        }
        _732 = _731;
    }
    else
    {
        _732 = true;
    }
    bool _741;
    if (PixelUniforms.colorStage[0].x != 1)
    {
        _741 = !((PixelUniforms.colorStage[0].w == 0) ? _732 : false);
    }
    else
    {
        _741 = false;
    }
    bool _749;
    if (_741)
    {
        bool _748;
        if (PixelUniforms.colorStage[0].x != 22)
        {
            _748 = PixelUniforms.colorStage[0].x == 23;
        }
        else
        {
            _748 = true;
        }
        _749 = _748;
    }
    else
    {
        _749 = false;
    }
    bool _753;
    if (_741)
    {
        _753 = !_749;
    }
    else
    {
        _753 = false;
    }
    float4 _1034;
    if (_753)
    {
        float4 _765;
        switch (_707)
        {
            case 0:
            {
                _765 = _427;
                break;
            }
            case 1:
            {
                _765 = _427;
                break;
            }
            case 2:
            {
                _765 = _705;
                break;
            }
            case 3:
            {
                _765 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _765 = _432;
                break;
            }
            default:
            {
                _765 = float4(0.0);
                break;
            }
        }
        float4 _771;
        if ((PixelUniforms.colorStage[0].y & 32) != 0)
        {
            _771 = _765.wwww;
        }
        else
        {
            _771 = _765;
        }
        float4 _777;
        if ((PixelUniforms.colorStage[0].y & 16) != 0)
        {
            _777 = float4(1.0) - _771;
        }
        else
        {
            _777 = _771;
        }
        float4 _789;
        switch (PixelUniforms.colorStage[0].z & 15)
        {
            case 0:
            {
                _789 = _427;
                break;
            }
            case 1:
            {
                _789 = _427;
                break;
            }
            case 2:
            {
                _789 = _705;
                break;
            }
            case 3:
            {
                _789 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _789 = _432;
                break;
            }
            default:
            {
                _789 = float4(0.0);
                break;
            }
        }
        float4 _795;
        if ((PixelUniforms.colorStage[0].z & 32) != 0)
        {
            _795 = _789.wwww;
        }
        else
        {
            _795 = _789;
        }
        float4 _801;
        if ((PixelUniforms.colorStage[0].z & 16) != 0)
        {
            _801 = float4(1.0) - _795;
        }
        else
        {
            _801 = _795;
        }
        float4 _904;
        switch (PixelUniforms.colorStage[0].x)
        {
            case 2:
            {
                _904 = _777;
                break;
            }
            case 3:
            {
                _904 = _801;
                break;
            }
            case 4:
            {
                _904 = _777 * _801;
                break;
            }
            case 5:
            {
                _904 = (_777 * _801) * 2.0;
                break;
            }
            case 6:
            {
                _904 = (_777 * _801) * 4.0;
                break;
            }
            case 7:
            {
                _904 = _777 + _801;
                break;
            }
            case 8:
            {
                _904 = (_777 + _801) - float4(0.5);
                break;
            }
            case 9:
            {
                _904 = ((_777 + _801) - float4(0.5)) * 2.0;
                break;
            }
            case 10:
            {
                _904 = _777 - _801;
                break;
            }
            case 11:
            {
                _904 = (_777 + _801) - (_777 * _801);
                break;
            }
            case 12:
            {
                _904 = mix(_801, _777, float4(_427.w));
                break;
            }
            case 13:
            {
                _904 = mix(_801, _777, float4(_705.w));
                break;
            }
            case 14:
            {
                _904 = mix(_801, _777, float4(PixelUniforms.textureFactor.w));
                break;
            }
            case 15:
            {
                _904 = _777 + (_801 * (1.0 - _705.w));
                break;
            }
            case 16:
            {
                _904 = mix(_801, _777, float4(_427.w));
                break;
            }
            case 18:
            {
                _904 = float4(_777.xyz + (_801.xyz * _777.w), _134);
                break;
            }
            case 19:
            {
                _904 = float4((_777.xyz * _801.xyz) + float3(_777.w), _134);
                break;
            }
            case 20:
            {
                _904 = float4((_801.xyz * (1.0 - _777.w)) + _777.xyz, _134);
                break;
            }
            case 21:
            {
                _904 = float4(((float3(1.0) - _777.xyz) * _801.xyz) + float3(_777.w), _134);
                break;
            }
            case 24:
            {
                _904 = float4(fast::clamp(dot(_777.xyz - float3(0.5), _801.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                break;
            }
            default:
            {
                _904 = _427;
                break;
            }
        }
        float _1028;
        if (PixelUniforms.alphaStage[0].x != 1)
        {
            float4 _921;
            switch (PixelUniforms.alphaStage[0].y & 15)
            {
                case 0:
                {
                    _921 = _427;
                    break;
                }
                case 1:
                {
                    _921 = _427;
                    break;
                }
                case 2:
                {
                    _921 = _705;
                    break;
                }
                case 3:
                {
                    _921 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _921 = _432;
                    break;
                }
                default:
                {
                    _921 = float4(0.0);
                    break;
                }
            }
            float4 _927;
            if ((PixelUniforms.alphaStage[0].y & 32) != 0)
            {
                _927 = _921.wwww;
            }
            else
            {
                _927 = _921;
            }
            float4 _933;
            if ((PixelUniforms.alphaStage[0].y & 16) != 0)
            {
                _933 = float4(1.0) - _927;
            }
            else
            {
                _933 = _927;
            }
            float4 _945;
            switch (PixelUniforms.alphaStage[0].z & 15)
            {
                case 0:
                {
                    _945 = _427;
                    break;
                }
                case 1:
                {
                    _945 = _427;
                    break;
                }
                case 2:
                {
                    _945 = _705;
                    break;
                }
                case 3:
                {
                    _945 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _945 = _432;
                    break;
                }
                default:
                {
                    _945 = float4(0.0);
                    break;
                }
            }
            float4 _951;
            if ((PixelUniforms.alphaStage[0].z & 32) != 0)
            {
                _951 = _945.wwww;
            }
            else
            {
                _951 = _945;
            }
            float4 _957;
            if ((PixelUniforms.alphaStage[0].z & 16) != 0)
            {
                _957 = float4(1.0) - _951;
            }
            else
            {
                _957 = _951;
            }
            float4 _1026;
            switch (PixelUniforms.alphaStage[0].x)
            {
                case 2:
                {
                    _1026 = _933;
                    break;
                }
                case 3:
                {
                    _1026 = _957;
                    break;
                }
                case 4:
                {
                    _1026 = _933 * _957;
                    break;
                }
                case 5:
                {
                    _1026 = (_933 * _957) * 2.0;
                    break;
                }
                case 6:
                {
                    _1026 = (_933 * _957) * 4.0;
                    break;
                }
                case 7:
                {
                    _1026 = _933 + _957;
                    break;
                }
                case 8:
                {
                    _1026 = (_933 + _957) - float4(0.5);
                    break;
                }
                case 9:
                {
                    _1026 = ((_933 + _957) - float4(0.5)) * 2.0;
                    break;
                }
                case 10:
                {
                    _1026 = _933 - _957;
                    break;
                }
                case 11:
                {
                    _1026 = (_933 + _957) - (_933 * _957);
                    break;
                }
                case 12:
                {
                    _1026 = mix(_957, _933, float4(_427.w));
                    break;
                }
                case 13:
                {
                    _1026 = mix(_957, _933, float4(_705.w));
                    break;
                }
                case 14:
                {
                    _1026 = mix(_957, _933, float4(PixelUniforms.textureFactor.w));
                    break;
                }
                case 15:
                {
                    _1026 = _933 + (_957 * (1.0 - _705.w));
                    break;
                }
                case 16:
                {
                    _1026 = mix(_957, _933, float4(_427.w));
                    break;
                }
                case 18:
                {
                    _1026 = float4(_136, _136, _136, _933.w);
                    break;
                }
                case 19:
                {
                    _1026 = float4(_136, _136, _136, _933.w);
                    break;
                }
                case 20:
                {
                    _1026 = float4(_136, _136, _136, _933.w);
                    break;
                }
                case 21:
                {
                    _1026 = float4(_136, _136, _136, _933.w);
                    break;
                }
                case 24:
                {
                    _1026 = float4(fast::clamp(dot(_933.xyz - float3(0.5), _957.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                    break;
                }
                default:
                {
                    _1026 = _427;
                    break;
                }
            }
            _1028 = _1026.w;
        }
        else
        {
            _1028 = _427.w;
        }
        _1034 = fast::clamp(float4(_904.xyz, _1028), float4(0.0), float4(1.0));
    }
    else
    {
        _1034 = _427;
    }
    float2 _1053;
    if (_749)
    {
        _1053 = float2((PixelUniforms.bumpMatrix[0].x * _705.x) + (PixelUniforms.bumpMatrix[0].z * _705.y), (PixelUniforms.bumpMatrix[0].y * _705.x) + (PixelUniforms.bumpMatrix[0].w * _705.y));
    }
    else
    {
        _1053 = float2(0.0);
    }
    bool _1059 = 1 == PixelUniforms.waterFlags.x;
    bool _1066;
    if (_560)
    {
        _1066 = _557 == 1;
    }
    else
    {
        _1066 = false;
    }
    float2 _1077;
    if (_1066)
    {
        _1077 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
    }
    else
    {
        _1077 = float2(0.0);
    }
    float4 _1161;
    do
    {
        float2 _1087 = (_139[1].xy / float2((_139[1].w != 0.0) ? _139[1].w : 1.0)) + ((_1053 + select(float2(0.0), _554, bool2(_1059))) + _1077);
        if ((_620 & 2) != 0)
        {
            uint2 _1094 = uint2(texture1.get_width(), texture1.get_height());
            float2 _1099 = float2(float(_1094.x), float(_1094.y));
            float2 _1101 = (_1087 * _1099) - float2(0.5);
            float2 _1102 = fract(_1101);
            float2 _1103 = _1101 - _1102;
            float2 _1104 = _1102 * _1102;
            float2 _1105 = _1104 * _1102;
            float2 _1106 = _1102 * 3.0;
            float2 _1108 = _1104 * 3.0;
            float2 _1114 = _1105 * 3.0;
            float2 _1116 = ((float2(4.0) - (_1104 * 6.0)) + _1114) * float2(0.16666667163372039794921875);
            float2 _1121 = _1105 * float2(0.16666667163372039794921875);
            float2 _1122 = ((((float2(1.0) - _1106) + _1108) - _1105) * float2(0.16666667163372039794921875)) + _1116;
            float2 _1123 = ((((float2(1.0) + _1106) + _1108) - _1114) * float2(0.16666667163372039794921875)) + _1121;
            float2 _1127 = ((_1103 - float2(0.5)) + (_1116 / _1122)) / _1099;
            float2 _1131 = ((_1103 + float2(1.5)) + (_1121 / _1123)) / _1099;
            float _1136 = _1122.x;
            float _1142 = _1123.x;
            _1161 = (((texture1.sample(texture1Smplr, _1127) * _1136) + (texture1.sample(texture1Smplr, float2(_1131.x, _1127.y)) * _1142)) * _1122.y) + (((texture1.sample(texture1Smplr, float2(_1127.x, _1131.y)) * _1136) + (texture1.sample(texture1Smplr, _1131) * _1142)) * _1123.y);
            break;
        }
        _1161 = texture1.sample(texture1Smplr, _1087);
        break;
    } while(false);
    bool _1165;
    if (_560)
    {
        _1165 = 1 == _557;
    }
    else
    {
        _1165 = false;
    }
    float4 _1172;
    if (_1165)
    {
        _1172 = mix(_1161, _585, float4(PixelUniforms.waterFrame.x));
    }
    else
    {
        _1172 = _1161;
    }
    int _1174 = PixelUniforms.colorStage[1].y & 15;
    bool _1181;
    if (_1174 != 2)
    {
        _1181 = (PixelUniforms.colorStage[1].z & 15) == 2;
    }
    else
    {
        _1181 = true;
    }
    bool _1199;
    if (!_1181)
    {
        bool _1198;
        if (PixelUniforms.alphaStage[1].x != 1)
        {
            bool _1197;
            if ((PixelUniforms.alphaStage[1].y & 15) != 2)
            {
                _1197 = (PixelUniforms.alphaStage[1].z & 15) == 2;
            }
            else
            {
                _1197 = true;
            }
            _1198 = _1197;
        }
        else
        {
            _1198 = false;
        }
        _1199 = _1198;
    }
    else
    {
        _1199 = true;
    }
    bool _1204;
    if (_741)
    {
        _1204 = PixelUniforms.colorStage[1].x != 1;
    }
    else
    {
        _1204 = false;
    }
    bool _1211;
    if (_1204)
    {
        _1211 = !((PixelUniforms.colorStage[1].w == 0) ? _1199 : false);
    }
    else
    {
        _1211 = false;
    }
    bool _1220;
    if (_1211)
    {
        bool _1219;
        if (PixelUniforms.colorStage[1].x != 22)
        {
            _1219 = PixelUniforms.colorStage[1].x == 23;
        }
        else
        {
            _1219 = true;
        }
        _1220 = _1219;
    }
    else
    {
        _1220 = false;
    }
    bool _1224;
    if (_1211)
    {
        _1224 = !_1220;
    }
    else
    {
        _1224 = false;
    }
    float4 _1507;
    if (_1224)
    {
        float4 _1237;
        switch (_1174)
        {
            case 0:
            {
                _1237 = _427;
                break;
            }
            case 1:
            {
                _1237 = _1034;
                break;
            }
            case 2:
            {
                _1237 = _1172;
                break;
            }
            case 3:
            {
                _1237 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1237 = _432;
                break;
            }
            default:
            {
                _1237 = float4(0.0);
                break;
            }
        }
        float4 _1243;
        if ((PixelUniforms.colorStage[1].y & 32) != 0)
        {
            _1243 = _1237.wwww;
        }
        else
        {
            _1243 = _1237;
        }
        float4 _1249;
        if ((PixelUniforms.colorStage[1].y & 16) != 0)
        {
            _1249 = float4(1.0) - _1243;
        }
        else
        {
            _1249 = _1243;
        }
        float4 _1261;
        switch (PixelUniforms.colorStage[1].z & 15)
        {
            case 0:
            {
                _1261 = _427;
                break;
            }
            case 1:
            {
                _1261 = _1034;
                break;
            }
            case 2:
            {
                _1261 = _1172;
                break;
            }
            case 3:
            {
                _1261 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1261 = _432;
                break;
            }
            default:
            {
                _1261 = float4(0.0);
                break;
            }
        }
        float4 _1267;
        if ((PixelUniforms.colorStage[1].z & 32) != 0)
        {
            _1267 = _1261.wwww;
        }
        else
        {
            _1267 = _1261;
        }
        float4 _1273;
        if ((PixelUniforms.colorStage[1].z & 16) != 0)
        {
            _1273 = float4(1.0) - _1267;
        }
        else
        {
            _1273 = _1267;
        }
        float4 _1376;
        switch (PixelUniforms.colorStage[1].x)
        {
            case 2:
            {
                _1376 = _1249;
                break;
            }
            case 3:
            {
                _1376 = _1273;
                break;
            }
            case 4:
            {
                _1376 = _1249 * _1273;
                break;
            }
            case 5:
            {
                _1376 = (_1249 * _1273) * 2.0;
                break;
            }
            case 6:
            {
                _1376 = (_1249 * _1273) * 4.0;
                break;
            }
            case 7:
            {
                _1376 = _1249 + _1273;
                break;
            }
            case 8:
            {
                _1376 = (_1249 + _1273) - float4(0.5);
                break;
            }
            case 9:
            {
                _1376 = ((_1249 + _1273) - float4(0.5)) * 2.0;
                break;
            }
            case 10:
            {
                _1376 = _1249 - _1273;
                break;
            }
            case 11:
            {
                _1376 = (_1249 + _1273) - (_1249 * _1273);
                break;
            }
            case 12:
            {
                _1376 = mix(_1273, _1249, float4(_427.w));
                break;
            }
            case 13:
            {
                _1376 = mix(_1273, _1249, float4(_1172.w));
                break;
            }
            case 14:
            {
                _1376 = mix(_1273, _1249, float4(PixelUniforms.textureFactor.w));
                break;
            }
            case 15:
            {
                _1376 = _1249 + (_1273 * (1.0 - _1172.w));
                break;
            }
            case 16:
            {
                _1376 = mix(_1273, _1249, float4(_1034.w));
                break;
            }
            case 18:
            {
                _1376 = float4(_1249.xyz + (_1273.xyz * _1249.w), _134);
                break;
            }
            case 19:
            {
                _1376 = float4((_1249.xyz * _1273.xyz) + float3(_1249.w), _134);
                break;
            }
            case 20:
            {
                _1376 = float4((_1273.xyz * (1.0 - _1249.w)) + _1249.xyz, _134);
                break;
            }
            case 21:
            {
                _1376 = float4(((float3(1.0) - _1249.xyz) * _1273.xyz) + float3(_1249.w), _134);
                break;
            }
            case 24:
            {
                _1376 = float4(fast::clamp(dot(_1249.xyz - float3(0.5), _1273.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                break;
            }
            default:
            {
                _1376 = _1034;
                break;
            }
        }
        float _1501;
        if (PixelUniforms.alphaStage[1].x != 1)
        {
            float4 _1393;
            switch (PixelUniforms.alphaStage[1].y & 15)
            {
                case 0:
                {
                    _1393 = _427;
                    break;
                }
                case 1:
                {
                    _1393 = _1034;
                    break;
                }
                case 2:
                {
                    _1393 = _1172;
                    break;
                }
                case 3:
                {
                    _1393 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1393 = _432;
                    break;
                }
                default:
                {
                    _1393 = float4(0.0);
                    break;
                }
            }
            float4 _1399;
            if ((PixelUniforms.alphaStage[1].y & 32) != 0)
            {
                _1399 = _1393.wwww;
            }
            else
            {
                _1399 = _1393;
            }
            float4 _1405;
            if ((PixelUniforms.alphaStage[1].y & 16) != 0)
            {
                _1405 = float4(1.0) - _1399;
            }
            else
            {
                _1405 = _1399;
            }
            float4 _1417;
            switch (PixelUniforms.alphaStage[1].z & 15)
            {
                case 0:
                {
                    _1417 = _427;
                    break;
                }
                case 1:
                {
                    _1417 = _1034;
                    break;
                }
                case 2:
                {
                    _1417 = _1172;
                    break;
                }
                case 3:
                {
                    _1417 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1417 = _432;
                    break;
                }
                default:
                {
                    _1417 = float4(0.0);
                    break;
                }
            }
            float4 _1423;
            if ((PixelUniforms.alphaStage[1].z & 32) != 0)
            {
                _1423 = _1417.wwww;
            }
            else
            {
                _1423 = _1417;
            }
            float4 _1429;
            if ((PixelUniforms.alphaStage[1].z & 16) != 0)
            {
                _1429 = float4(1.0) - _1423;
            }
            else
            {
                _1429 = _1423;
            }
            float4 _1499;
            switch (PixelUniforms.alphaStage[1].x)
            {
                case 2:
                {
                    _1499 = _1405;
                    break;
                }
                case 3:
                {
                    _1499 = _1429;
                    break;
                }
                case 4:
                {
                    _1499 = _1405 * _1429;
                    break;
                }
                case 5:
                {
                    _1499 = (_1405 * _1429) * 2.0;
                    break;
                }
                case 6:
                {
                    _1499 = (_1405 * _1429) * 4.0;
                    break;
                }
                case 7:
                {
                    _1499 = _1405 + _1429;
                    break;
                }
                case 8:
                {
                    _1499 = (_1405 + _1429) - float4(0.5);
                    break;
                }
                case 9:
                {
                    _1499 = ((_1405 + _1429) - float4(0.5)) * 2.0;
                    break;
                }
                case 10:
                {
                    _1499 = _1405 - _1429;
                    break;
                }
                case 11:
                {
                    _1499 = (_1405 + _1429) - (_1405 * _1429);
                    break;
                }
                case 12:
                {
                    _1499 = mix(_1429, _1405, float4(_427.w));
                    break;
                }
                case 13:
                {
                    _1499 = mix(_1429, _1405, float4(_1172.w));
                    break;
                }
                case 14:
                {
                    _1499 = mix(_1429, _1405, float4(PixelUniforms.textureFactor.w));
                    break;
                }
                case 15:
                {
                    _1499 = _1405 + (_1429 * (1.0 - _1172.w));
                    break;
                }
                case 16:
                {
                    _1499 = mix(_1429, _1405, float4(_1034.w));
                    break;
                }
                case 18:
                {
                    _1499 = float4(_136, _136, _136, _1405.w);
                    break;
                }
                case 19:
                {
                    _1499 = float4(_136, _136, _136, _1405.w);
                    break;
                }
                case 20:
                {
                    _1499 = float4(_136, _136, _136, _1405.w);
                    break;
                }
                case 21:
                {
                    _1499 = float4(_136, _136, _136, _1405.w);
                    break;
                }
                case 24:
                {
                    _1499 = float4(fast::clamp(dot(_1405.xyz - float3(0.5), _1429.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                    break;
                }
                default:
                {
                    _1499 = _1034;
                    break;
                }
            }
            _1501 = _1499.w;
        }
        else
        {
            _1501 = _1034.w;
        }
        _1507 = fast::clamp(float4(_1376.xyz, _1501), float4(0.0), float4(1.0));
    }
    else
    {
        _1507 = _1034;
    }
    float2 _1526;
    if (_1220)
    {
        _1526 = float2((PixelUniforms.bumpMatrix[1].x * _1172.x) + (PixelUniforms.bumpMatrix[1].z * _1172.y), (PixelUniforms.bumpMatrix[1].y * _1172.x) + (PixelUniforms.bumpMatrix[1].w * _1172.y));
    }
    else
    {
        _1526 = float2(0.0);
    }
    bool _1539;
    if (_560)
    {
        _1539 = _557 == 2;
    }
    else
    {
        _1539 = false;
    }
    float2 _1550;
    if (_1539)
    {
        _1550 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
    }
    else
    {
        _1550 = float2(0.0);
    }
    float4 _1634;
    do
    {
        float2 _1560 = (_139[2].xy / float2((_139[2].w != 0.0) ? _139[2].w : 1.0)) + ((_1526 + select(float2(0.0), _554, bool2(2 == PixelUniforms.waterFlags.x))) + _1550);
        if ((_620 & 4) != 0)
        {
            uint2 _1567 = uint2(texture2.get_width(), texture2.get_height());
            float2 _1572 = float2(float(_1567.x), float(_1567.y));
            float2 _1574 = (_1560 * _1572) - float2(0.5);
            float2 _1575 = fract(_1574);
            float2 _1576 = _1574 - _1575;
            float2 _1577 = _1575 * _1575;
            float2 _1578 = _1577 * _1575;
            float2 _1579 = _1575 * 3.0;
            float2 _1581 = _1577 * 3.0;
            float2 _1587 = _1578 * 3.0;
            float2 _1589 = ((float2(4.0) - (_1577 * 6.0)) + _1587) * float2(0.16666667163372039794921875);
            float2 _1594 = _1578 * float2(0.16666667163372039794921875);
            float2 _1595 = ((((float2(1.0) - _1579) + _1581) - _1578) * float2(0.16666667163372039794921875)) + _1589;
            float2 _1596 = ((((float2(1.0) + _1579) + _1581) - _1587) * float2(0.16666667163372039794921875)) + _1594;
            float2 _1600 = ((_1576 - float2(0.5)) + (_1589 / _1595)) / _1572;
            float2 _1604 = ((_1576 + float2(1.5)) + (_1594 / _1596)) / _1572;
            float _1609 = _1595.x;
            float _1615 = _1596.x;
            _1634 = (((texture2.sample(texture2Smplr, _1600) * _1609) + (texture2.sample(texture2Smplr, float2(_1604.x, _1600.y)) * _1615)) * _1595.y) + (((texture2.sample(texture2Smplr, float2(_1600.x, _1604.y)) * _1609) + (texture2.sample(texture2Smplr, _1604) * _1615)) * _1596.y);
            break;
        }
        _1634 = texture2.sample(texture2Smplr, _1560);
        break;
    } while(false);
    bool _1638;
    if (_560)
    {
        _1638 = 2 == _557;
    }
    else
    {
        _1638 = false;
    }
    float4 _1645;
    if (_1638)
    {
        _1645 = mix(_1634, _585, float4(PixelUniforms.waterFrame.x));
    }
    else
    {
        _1645 = _1634;
    }
    int _1647 = PixelUniforms.colorStage[2].y & 15;
    bool _1654;
    if (_1647 != 2)
    {
        _1654 = (PixelUniforms.colorStage[2].z & 15) == 2;
    }
    else
    {
        _1654 = true;
    }
    bool _1672;
    if (!_1654)
    {
        bool _1671;
        if (PixelUniforms.alphaStage[2].x != 1)
        {
            bool _1670;
            if ((PixelUniforms.alphaStage[2].y & 15) != 2)
            {
                _1670 = (PixelUniforms.alphaStage[2].z & 15) == 2;
            }
            else
            {
                _1670 = true;
            }
            _1671 = _1670;
        }
        else
        {
            _1671 = false;
        }
        _1672 = _1671;
    }
    else
    {
        _1672 = true;
    }
    bool _1677;
    if (_1211)
    {
        _1677 = PixelUniforms.colorStage[2].x != 1;
    }
    else
    {
        _1677 = false;
    }
    bool _1684;
    if (_1677)
    {
        _1684 = !((PixelUniforms.colorStage[2].w == 0) ? _1672 : false);
    }
    else
    {
        _1684 = false;
    }
    bool _1693;
    if (_1684)
    {
        bool _1692;
        if (PixelUniforms.colorStage[2].x != 22)
        {
            _1692 = PixelUniforms.colorStage[2].x == 23;
        }
        else
        {
            _1692 = true;
        }
        _1693 = _1692;
    }
    else
    {
        _1693 = false;
    }
    bool _1697;
    if (_1684)
    {
        _1697 = !_1693;
    }
    else
    {
        _1697 = false;
    }
    float4 _1980;
    if (_1697)
    {
        float4 _1710;
        switch (_1647)
        {
            case 0:
            {
                _1710 = _427;
                break;
            }
            case 1:
            {
                _1710 = _1507;
                break;
            }
            case 2:
            {
                _1710 = _1645;
                break;
            }
            case 3:
            {
                _1710 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1710 = _432;
                break;
            }
            default:
            {
                _1710 = float4(0.0);
                break;
            }
        }
        float4 _1716;
        if ((PixelUniforms.colorStage[2].y & 32) != 0)
        {
            _1716 = _1710.wwww;
        }
        else
        {
            _1716 = _1710;
        }
        float4 _1722;
        if ((PixelUniforms.colorStage[2].y & 16) != 0)
        {
            _1722 = float4(1.0) - _1716;
        }
        else
        {
            _1722 = _1716;
        }
        float4 _1734;
        switch (PixelUniforms.colorStage[2].z & 15)
        {
            case 0:
            {
                _1734 = _427;
                break;
            }
            case 1:
            {
                _1734 = _1507;
                break;
            }
            case 2:
            {
                _1734 = _1645;
                break;
            }
            case 3:
            {
                _1734 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _1734 = _432;
                break;
            }
            default:
            {
                _1734 = float4(0.0);
                break;
            }
        }
        float4 _1740;
        if ((PixelUniforms.colorStage[2].z & 32) != 0)
        {
            _1740 = _1734.wwww;
        }
        else
        {
            _1740 = _1734;
        }
        float4 _1746;
        if ((PixelUniforms.colorStage[2].z & 16) != 0)
        {
            _1746 = float4(1.0) - _1740;
        }
        else
        {
            _1746 = _1740;
        }
        float4 _1849;
        switch (PixelUniforms.colorStage[2].x)
        {
            case 2:
            {
                _1849 = _1722;
                break;
            }
            case 3:
            {
                _1849 = _1746;
                break;
            }
            case 4:
            {
                _1849 = _1722 * _1746;
                break;
            }
            case 5:
            {
                _1849 = (_1722 * _1746) * 2.0;
                break;
            }
            case 6:
            {
                _1849 = (_1722 * _1746) * 4.0;
                break;
            }
            case 7:
            {
                _1849 = _1722 + _1746;
                break;
            }
            case 8:
            {
                _1849 = (_1722 + _1746) - float4(0.5);
                break;
            }
            case 9:
            {
                _1849 = ((_1722 + _1746) - float4(0.5)) * 2.0;
                break;
            }
            case 10:
            {
                _1849 = _1722 - _1746;
                break;
            }
            case 11:
            {
                _1849 = (_1722 + _1746) - (_1722 * _1746);
                break;
            }
            case 12:
            {
                _1849 = mix(_1746, _1722, float4(_427.w));
                break;
            }
            case 13:
            {
                _1849 = mix(_1746, _1722, float4(_1645.w));
                break;
            }
            case 14:
            {
                _1849 = mix(_1746, _1722, float4(PixelUniforms.textureFactor.w));
                break;
            }
            case 15:
            {
                _1849 = _1722 + (_1746 * (1.0 - _1645.w));
                break;
            }
            case 16:
            {
                _1849 = mix(_1746, _1722, float4(_1507.w));
                break;
            }
            case 18:
            {
                _1849 = float4(_1722.xyz + (_1746.xyz * _1722.w), _134);
                break;
            }
            case 19:
            {
                _1849 = float4((_1722.xyz * _1746.xyz) + float3(_1722.w), _134);
                break;
            }
            case 20:
            {
                _1849 = float4((_1746.xyz * (1.0 - _1722.w)) + _1722.xyz, _134);
                break;
            }
            case 21:
            {
                _1849 = float4(((float3(1.0) - _1722.xyz) * _1746.xyz) + float3(_1722.w), _134);
                break;
            }
            case 24:
            {
                _1849 = float4(fast::clamp(dot(_1722.xyz - float3(0.5), _1746.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                break;
            }
            default:
            {
                _1849 = _1507;
                break;
            }
        }
        float _1974;
        if (PixelUniforms.alphaStage[2].x != 1)
        {
            float4 _1866;
            switch (PixelUniforms.alphaStage[2].y & 15)
            {
                case 0:
                {
                    _1866 = _427;
                    break;
                }
                case 1:
                {
                    _1866 = _1507;
                    break;
                }
                case 2:
                {
                    _1866 = _1645;
                    break;
                }
                case 3:
                {
                    _1866 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1866 = _432;
                    break;
                }
                default:
                {
                    _1866 = float4(0.0);
                    break;
                }
            }
            float4 _1872;
            if ((PixelUniforms.alphaStage[2].y & 32) != 0)
            {
                _1872 = _1866.wwww;
            }
            else
            {
                _1872 = _1866;
            }
            float4 _1878;
            if ((PixelUniforms.alphaStage[2].y & 16) != 0)
            {
                _1878 = float4(1.0) - _1872;
            }
            else
            {
                _1878 = _1872;
            }
            float4 _1890;
            switch (PixelUniforms.alphaStage[2].z & 15)
            {
                case 0:
                {
                    _1890 = _427;
                    break;
                }
                case 1:
                {
                    _1890 = _1507;
                    break;
                }
                case 2:
                {
                    _1890 = _1645;
                    break;
                }
                case 3:
                {
                    _1890 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1890 = _432;
                    break;
                }
                default:
                {
                    _1890 = float4(0.0);
                    break;
                }
            }
            float4 _1896;
            if ((PixelUniforms.alphaStage[2].z & 32) != 0)
            {
                _1896 = _1890.wwww;
            }
            else
            {
                _1896 = _1890;
            }
            float4 _1902;
            if ((PixelUniforms.alphaStage[2].z & 16) != 0)
            {
                _1902 = float4(1.0) - _1896;
            }
            else
            {
                _1902 = _1896;
            }
            float4 _1972;
            switch (PixelUniforms.alphaStage[2].x)
            {
                case 2:
                {
                    _1972 = _1878;
                    break;
                }
                case 3:
                {
                    _1972 = _1902;
                    break;
                }
                case 4:
                {
                    _1972 = _1878 * _1902;
                    break;
                }
                case 5:
                {
                    _1972 = (_1878 * _1902) * 2.0;
                    break;
                }
                case 6:
                {
                    _1972 = (_1878 * _1902) * 4.0;
                    break;
                }
                case 7:
                {
                    _1972 = _1878 + _1902;
                    break;
                }
                case 8:
                {
                    _1972 = (_1878 + _1902) - float4(0.5);
                    break;
                }
                case 9:
                {
                    _1972 = ((_1878 + _1902) - float4(0.5)) * 2.0;
                    break;
                }
                case 10:
                {
                    _1972 = _1878 - _1902;
                    break;
                }
                case 11:
                {
                    _1972 = (_1878 + _1902) - (_1878 * _1902);
                    break;
                }
                case 12:
                {
                    _1972 = mix(_1902, _1878, float4(_427.w));
                    break;
                }
                case 13:
                {
                    _1972 = mix(_1902, _1878, float4(_1645.w));
                    break;
                }
                case 14:
                {
                    _1972 = mix(_1902, _1878, float4(PixelUniforms.textureFactor.w));
                    break;
                }
                case 15:
                {
                    _1972 = _1878 + (_1902 * (1.0 - _1645.w));
                    break;
                }
                case 16:
                {
                    _1972 = mix(_1902, _1878, float4(_1507.w));
                    break;
                }
                case 18:
                {
                    _1972 = float4(_136, _136, _136, _1878.w);
                    break;
                }
                case 19:
                {
                    _1972 = float4(_136, _136, _136, _1878.w);
                    break;
                }
                case 20:
                {
                    _1972 = float4(_136, _136, _136, _1878.w);
                    break;
                }
                case 21:
                {
                    _1972 = float4(_136, _136, _136, _1878.w);
                    break;
                }
                case 24:
                {
                    _1972 = float4(fast::clamp(dot(_1878.xyz - float3(0.5), _1902.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                    break;
                }
                default:
                {
                    _1972 = _1507;
                    break;
                }
            }
            _1974 = _1972.w;
        }
        else
        {
            _1974 = _1507.w;
        }
        _1980 = fast::clamp(float4(_1849.xyz, _1974), float4(0.0), float4(1.0));
    }
    else
    {
        _1980 = _1507;
    }
    float4 _1990;
    if (PixelUniforms.pixelFlags.y != 0)
    {
        float3 _1988 = fast::clamp(_1980.xyz + _428, float3(0.0), float3(1.0));
        _1990 = float4(_1988.x, _1988.y, _1988.z, _1980.w);
    }
    else
    {
        _1990 = _1980;
    }
    float _1992 = fwidth(_1990.w);
    float4 _2044;
    if (PixelUniforms.coverage.x != 0)
    {
        float _2039 = fast::clamp(((_1990.w - (float(PixelUniforms.pixelFlags.w) * 0.0039215688593685626983642578125)) / precise::max(_1992, 9.9999997473787516355514526367188e-05)) + 0.5, 0.0, 1.0);
        float4 _2040 = _1990;
        _2040.w = _2039;
        if (_2039 <= 0.0)
        {
            discard_fragment();
        }
        _2044 = _2040;
    }
    else
    {
        bool _2028;
        if (PixelUniforms.pixelFlags.z != 0)
        {
            int _2010 = int(floor((fast::clamp(_1990.w, 0.0, 1.0) * 255.0) + 0.5));
            bool _2026;
            switch (PixelUniforms.pixelFlags.z)
            {
                case 1:
                {
                    _2026 = false;
                    break;
                }
                case 2:
                {
                    _2026 = _2010 < PixelUniforms.pixelFlags.w;
                    break;
                }
                case 3:
                {
                    _2026 = _2010 == PixelUniforms.pixelFlags.w;
                    break;
                }
                case 4:
                {
                    _2026 = _2010 <= PixelUniforms.pixelFlags.w;
                    break;
                }
                case 5:
                {
                    _2026 = _2010 > PixelUniforms.pixelFlags.w;
                    break;
                }
                case 6:
                {
                    _2026 = _2010 != PixelUniforms.pixelFlags.w;
                    break;
                }
                case 7:
                {
                    _2026 = _2010 >= PixelUniforms.pixelFlags.w;
                    break;
                }
                default:
                {
                    _2026 = true;
                    break;
                }
            }
            _2028 = !_2026;
        }
        else
        {
            _2028 = false;
        }
        if (_2028)
        {
            discard_fragment();
        }
        _2044 = _1990;
    }
    if (PixelUniforms.dither.z != 0.0)
    {
        int _2054 = int(gl_FragCoord.y);
        int _2056 = (int(gl_FragCoord.x) & 7) ^ (_2054 & 7);
        float _2076 = (float(((((((_2056 & 1) << 5) | ((_2054 & 1) << 4)) | ((_2056 & 2) << 2)) | ((_2054 & 2) << 1)) | ((_2056 & 4) >> 1)) | ((_2054 & 4) >> 2)) + 0.5) * 0.015625;
        bool _2085;
        if ((isunordered(_2076, PixelUniforms.dither.x) || _2076 >= PixelUniforms.dither.x))
        {
            _2085 = _2076 >= PixelUniforms.dither.y;
        }
        else
        {
            _2085 = true;
        }
        if (_2085)
        {
            discard_fragment();
        }
    }
    float4 _2361;
    float _2362;
    if (PixelUniforms.shadow.x != 0)
    {
        float _2357;
        do
        {
            float4 _2098 = float4(in.in_var_TEXCOORD5.xyz, 1.0);
            float _2107 = dot(_2098, PixelUniforms.shadowRows[2]);
            float3 _2108 = float3(dot(_2098, PixelUniforms.shadowRows[0]), dot(_2098, PixelUniforms.shadowRows[1]), _2107);
            float3 _2117 = floor((_2108 * ShadowUniforms.sliceScale.xyz) + ShadowUniforms.sliceOffset.xyz);
            float _2118 = _2117.x;
            bool _2124;
            if ((isunordered(_2118, 0.0) || _2118 >= 0.0))
            {
                _2124 = _2117.y < 0.0;
            }
            else
            {
                _2124 = true;
            }
            bool _2130;
            if (!_2124)
            {
                _2130 = _2117.z < 0.0;
            }
            else
            {
                _2130 = true;
            }
            bool _2135;
            if (!_2130)
            {
                _2135 = _2118 > 23.0;
            }
            else
            {
                _2135 = true;
            }
            bool _2141;
            if (!_2135)
            {
                _2141 = _2117.y > 23.0;
            }
            else
            {
                _2141 = true;
            }
            bool _2147;
            if (!_2141)
            {
                _2147 = _2117.z > 23.0;
            }
            else
            {
                _2147 = true;
            }
            if (_2147)
            {
                _2357 = 1.0;
                break;
            }
            int _2150 = int(_2118);
            int _2154 = int(_2117.y);
            int _2158 = int(_2117.z);
            int _2168 = ((PixelUniforms.shadow.y & ShadowUniforms.slicesXY[_2150].x) & ShadowUniforms.slicesXY[_2154].z) & ShadowUniforms.slicesZ[_2158].x;
            int _2176 = ((PixelUniforms.shadow.z & ShadowUniforms.slicesXY[_2150].y) & ShadowUniforms.slicesXY[_2154].w) & ShadowUniforms.slicesZ[_2158].y;
            float3 _2177 = cross(_149, _150);
            float _2178 = dot(_2177, _2177);
            float3 _2186;
            if (_2178 > 0.0)
            {
                _2186 = _2177 * (1.0 / sqrt(_2178));
            }
            else
            {
                _2186 = float3(0.0);
            }
            float3 _2192;
            if (dot(_2186, in.in_var_TEXCOORD5.xyz) > 0.0)
            {
                _2192 = -_2186;
            }
            else
            {
                _2192 = _2186;
            }
            float _2194 = dot(_2192, PixelUniforms.shadowRows[2].xyz);
            float _2203 = ((_2107 - ShadowUniforms.sun.y) * ShadowUniforms.sun.z) - ShadowUniforms.sun.w;
            float _2205;
            _2205 = 1.0;
            float _2206;
            int _2209;
            int _2211;
            int _2208 = _2176;
            int _2210 = _2168;
            for (;;)
            {
                bool _2218;
                if (_2210 == 0)
                {
                    _2218 = _2208 != 0;
                }
                else
                {
                    _2218 = true;
                }
                if (_2218)
                {
                    int _2235;
                    if (_2210 != 0)
                    {
                        _2209 = _2208;
                        _2211 = _2210 & (_2210 - 1);
                        _2235 = int(spvFindLSB(uint(_2210)));
                    }
                    else
                    {
                        _2209 = _2208 & (_2208 - 1);
                        _2211 = _2210;
                        _2235 = 32 + int(spvFindLSB(uint(_2208)));
                    }
                    float2 _2244 = (_2108.xy * ShadowUniforms.casterMap[_2235].xy) + ShadowUniforms.casterMap[_2235].zw;
                    float _2245 = _2244.x;
                    bool _2253;
                    if ((isunordered(_2245, ShadowUniforms.casterTile[_2235].x) || _2245 >= ShadowUniforms.casterTile[_2235].x))
                    {
                        _2253 = _2244.y < ShadowUniforms.casterTile[_2235].y;
                    }
                    else
                    {
                        _2253 = true;
                    }
                    bool _2259;
                    if (!_2253)
                    {
                        _2259 = _2245 > ShadowUniforms.casterTile[_2235].z;
                    }
                    else
                    {
                        _2259 = true;
                    }
                    bool _2266;
                    if (!_2259)
                    {
                        _2266 = _2244.y > ShadowUniforms.casterTile[_2235].w;
                    }
                    else
                    {
                        _2266 = true;
                    }
                    if (_2266)
                    {
                        _2206 = _2205;
                        _2205 = _2206;
                        _2208 = _2209;
                        _2210 = _2211;
                        continue;
                    }
                    float _2274 = (_2107 - ShadowUniforms.casterFade[_2235].x) * ShadowUniforms.casterFade[_2235].y;
                    bool _2279;
                    if ((isunordered(_2274, 0.0) || _2274 >= 0.0))
                    {
                        _2279 = _2274 > 1.0;
                    }
                    else
                    {
                        _2279 = true;
                    }
                    if (_2279)
                    {
                        _2206 = _2205;
                        _2205 = _2206;
                        _2208 = _2209;
                        _2210 = _2211;
                        continue;
                    }
                    float _2290 = (ShadowUniforms.casterFade[_2235].z * (1.0 - _2274)) * fast::clamp(((ShadowUniforms.casterFade[_2235].w - _2194) * 10.0) + 0.5, 0.0, 1.0);
                    if ((1.0 - _2290) >= _2205)
                    {
                        _2206 = _2205;
                        _2205 = _2206;
                        _2208 = _2209;
                        _2210 = _2211;
                        continue;
                    }
                    float2 _2295 = floor(_2244);
                    float2 _2296 = _2244 - _2295;
                    float _2298;
                    _2298 = 0.0;
                    float _2299;
                    for (int _2301 = 0; _2301 < 4; _2298 = _2299, _2301++)
                    {
                        _2299 = _2298;
                        float _2307;
                        for (int _2309 = 0; _2309 < 4; _2299 = _2307, _2309++)
                        {
                            float _2352;
                            if (texture3.read(uint2(int3(int2(_2295 + float2(float(_2309 - 1), float(_2301 - 1))), 0).xy), 0).x < _2203)
                            {
                                float _2333 = _2296.x;
                                float _2341;
                                if (_2309 == 0)
                                {
                                    _2341 = 1.0 - _2333;
                                }
                                else
                                {
                                    _2341 = (_2309 == 3) ? _2333 : 1.0;
                                }
                                float _2342 = _2296.y;
                                float _2350;
                                if (_2301 == 0)
                                {
                                    _2350 = 1.0 - _2342;
                                }
                                else
                                {
                                    _2350 = (_2301 == 3) ? _2342 : 1.0;
                                }
                                _2352 = _2341 * _2350;
                            }
                            else
                            {
                                _2352 = 0.0;
                            }
                            _2307 = _2299 + _2352;
                        }
                    }
                    _2206 = precise::min(_2205, 1.0 - (_2290 * (_2298 * 0.111111111938953399658203125)));
                    _2205 = _2206;
                    _2208 = _2209;
                    _2210 = _2211;
                    continue;
                }
                else
                {
                    break;
                }
            }
            _2357 = _2205;
            break;
        } while(false);
        float3 _2359 = _2044.xyz * _2357;
        _2361 = float4(_2359.x, _2359.y, _2359.z, _2044.w);
        _2362 = _2357;
    }
    else
    {
        _2361 = _2044;
        _2362 = 1.0;
    }
    bool _2371;
    if ((isunordered(PixelUniforms.water.x, 0.0) || PixelUniforms.water.x <= 0.0))
    {
        _2371 = PixelUniforms.waterFlags.w != 0;
    }
    else
    {
        _2371 = true;
    }
    float2 _3011;
    if (_2371)
    {
        uint _2397;
        uint _2398;
        if (_591)
        {
            uint2 _2394 = uint2(texture0.get_width(), texture0.get_height());
            _2397 = _2394.y;
            _2398 = _2394.x;
        }
        else
        {
            uint _2390;
            uint _2391;
            if (_1059)
            {
                uint2 _2387 = uint2(texture1.get_width(), texture1.get_height());
                _2390 = _2387.y;
                _2391 = _2387.x;
            }
            else
            {
                uint2 _2382 = uint2(texture2.get_width(), texture2.get_height());
                _2390 = _2382.y;
                _2391 = _2382.x;
            }
            _2397 = _2390;
            _2398 = _2391;
        }
        bool _2436;
        float2 _2403 = float2(1.0) / precise::max(float2(float(_2398), float(_2397)), float2(1.0));
        float4 _2603;
        do
        {
            bool _2411;
            if (_560)
            {
                _2411 = _557 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2411 = false;
            }
            float2 _2422;
            if (_2411)
            {
                _2422 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
            }
            else
            {
                _2422 = float2(0.0);
            }
            float2 _2431;
            float4 _2583;
            do
            {
                _2431 = _139[PixelUniforms.waterFlags.x].xy / float2((_139[PixelUniforms.waterFlags.x].w != 0.0) ? _139[PixelUniforms.waterFlags.x].w : 1.0);
                float2 _2432 = _2431 + (_554 + _2422);
                _2436 = (_620 & (1 << (PixelUniforms.waterFlags.x & 31))) != 0;
                if (_2436)
                {
                    uint _2462;
                    uint _2463;
                    if (_591)
                    {
                        uint2 _2459 = uint2(texture0.get_width(), texture0.get_height());
                        _2462 = _2459.y;
                        _2463 = _2459.x;
                    }
                    else
                    {
                        uint _2455;
                        uint _2456;
                        if (_1059)
                        {
                            uint2 _2452 = uint2(texture1.get_width(), texture1.get_height());
                            _2455 = _2452.y;
                            _2456 = _2452.x;
                        }
                        else
                        {
                            uint2 _2447 = uint2(texture2.get_width(), texture2.get_height());
                            _2455 = _2447.y;
                            _2456 = _2447.x;
                        }
                        _2462 = _2455;
                        _2463 = _2456;
                    }
                    float2 _2466 = float2(float(_2463), float(_2462));
                    float2 _2468 = (_2432 * _2466) - float2(0.5);
                    float2 _2469 = fract(_2468);
                    float2 _2470 = _2468 - _2469;
                    float2 _2471 = _2469 * _2469;
                    float2 _2472 = _2471 * _2469;
                    float2 _2473 = _2469 * 3.0;
                    float2 _2475 = _2471 * 3.0;
                    float2 _2481 = _2472 * 3.0;
                    float2 _2483 = ((float2(4.0) - (_2471 * 6.0)) + _2481) * float2(0.16666667163372039794921875);
                    float2 _2488 = _2472 * float2(0.16666667163372039794921875);
                    float2 _2489 = ((((float2(1.0) - _2473) + _2475) - _2472) * float2(0.16666667163372039794921875)) + _2483;
                    float2 _2490 = ((((float2(1.0) + _2473) + _2475) - _2481) * float2(0.16666667163372039794921875)) + _2488;
                    float2 _2494 = ((_2470 - float2(0.5)) + (_2483 / _2489)) / _2466;
                    float2 _2498 = ((_2470 + float2(1.5)) + (_2488 / _2490)) / _2466;
                    float4 _2513;
                    do
                    {
                        if (_591)
                        {
                            _2513 = texture0.sample(texture0Smplr, _2494);
                            break;
                        }
                        if (_1059)
                        {
                            _2513 = texture1.sample(texture1Smplr, _2494);
                            break;
                        }
                        _2513 = texture2.sample(texture2Smplr, _2494);
                        break;
                    } while(false);
                    float _2514 = _2489.x;
                    float2 _2517 = float2(_2498.x, _2494.y);
                    float4 _2530;
                    do
                    {
                        if (_591)
                        {
                            _2530 = texture0.sample(texture0Smplr, _2517);
                            break;
                        }
                        if (_1059)
                        {
                            _2530 = texture1.sample(texture1Smplr, _2517);
                            break;
                        }
                        _2530 = texture2.sample(texture2Smplr, _2517);
                        break;
                    } while(false);
                    float _2531 = _2490.x;
                    float2 _2537 = float2(_2494.x, _2498.y);
                    float4 _2550;
                    do
                    {
                        if (_591)
                        {
                            _2550 = texture0.sample(texture0Smplr, _2537);
                            break;
                        }
                        if (_1059)
                        {
                            _2550 = texture1.sample(texture1Smplr, _2537);
                            break;
                        }
                        _2550 = texture2.sample(texture2Smplr, _2537);
                        break;
                    } while(false);
                    float4 _2564;
                    do
                    {
                        if (_591)
                        {
                            _2564 = texture0.sample(texture0Smplr, _2498);
                            break;
                        }
                        if (_1059)
                        {
                            _2564 = texture1.sample(texture1Smplr, _2498);
                            break;
                        }
                        _2564 = texture2.sample(texture2Smplr, _2498);
                        break;
                    } while(false);
                    _2583 = (((_2513 * _2514) + (_2530 * _2531)) * _2489.y) + (((_2550 * _2514) + (_2564 * _2531)) * _2490.y);
                    break;
                }
                float4 _2582;
                do
                {
                    if (_591)
                    {
                        _2582 = texture0.sample(texture0Smplr, _2432);
                        break;
                    }
                    if (_1059)
                    {
                        _2582 = texture1.sample(texture1Smplr, _2432);
                        break;
                    }
                    _2582 = texture2.sample(texture2Smplr, _2432);
                    break;
                } while(false);
                _2583 = _2582;
                break;
            } while(false);
            bool _2587;
            if (_560)
            {
                _2587 = _557 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2587 = false;
            }
            if (_2587)
            {
                _2603 = mix(_2583, texture4.sample(texture4Smplr, ((_2431 + _554) + (PixelUniforms.waterDrift.xy * (1.0 - PixelUniforms.waterFrame.x)))), float4(PixelUniforms.waterFrame.x));
                break;
            }
            _2603 = _2583;
            break;
        } while(false);
        float _2605 = dot(_2603.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625));
        float2 _2610 = _554 + float2(2.0 * _2403.x, 0.0);
        float4 _2804;
        do
        {
            bool _2616;
            if (_560)
            {
                _2616 = _557 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2616 = false;
            }
            float2 _2627;
            if (_2616)
            {
                _2627 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
            }
            else
            {
                _2627 = float2(0.0);
            }
            float2 _2636;
            float4 _2784;
            do
            {
                _2636 = _139[PixelUniforms.waterFlags.x].xy / float2((_139[PixelUniforms.waterFlags.x].w != 0.0) ? _139[PixelUniforms.waterFlags.x].w : 1.0);
                float2 _2637 = _2636 + (_2610 + _2627);
                if (_2436)
                {
                    uint _2663;
                    uint _2664;
                    if (_591)
                    {
                        uint2 _2660 = uint2(texture0.get_width(), texture0.get_height());
                        _2663 = _2660.y;
                        _2664 = _2660.x;
                    }
                    else
                    {
                        uint _2656;
                        uint _2657;
                        if (_1059)
                        {
                            uint2 _2653 = uint2(texture1.get_width(), texture1.get_height());
                            _2656 = _2653.y;
                            _2657 = _2653.x;
                        }
                        else
                        {
                            uint2 _2648 = uint2(texture2.get_width(), texture2.get_height());
                            _2656 = _2648.y;
                            _2657 = _2648.x;
                        }
                        _2663 = _2656;
                        _2664 = _2657;
                    }
                    float2 _2667 = float2(float(_2664), float(_2663));
                    float2 _2669 = (_2637 * _2667) - float2(0.5);
                    float2 _2670 = fract(_2669);
                    float2 _2671 = _2669 - _2670;
                    float2 _2672 = _2670 * _2670;
                    float2 _2673 = _2672 * _2670;
                    float2 _2674 = _2670 * 3.0;
                    float2 _2676 = _2672 * 3.0;
                    float2 _2682 = _2673 * 3.0;
                    float2 _2684 = ((float2(4.0) - (_2672 * 6.0)) + _2682) * float2(0.16666667163372039794921875);
                    float2 _2689 = _2673 * float2(0.16666667163372039794921875);
                    float2 _2690 = ((((float2(1.0) - _2674) + _2676) - _2673) * float2(0.16666667163372039794921875)) + _2684;
                    float2 _2691 = ((((float2(1.0) + _2674) + _2676) - _2682) * float2(0.16666667163372039794921875)) + _2689;
                    float2 _2695 = ((_2671 - float2(0.5)) + (_2684 / _2690)) / _2667;
                    float2 _2699 = ((_2671 + float2(1.5)) + (_2689 / _2691)) / _2667;
                    float4 _2714;
                    do
                    {
                        if (_591)
                        {
                            _2714 = texture0.sample(texture0Smplr, _2695);
                            break;
                        }
                        if (_1059)
                        {
                            _2714 = texture1.sample(texture1Smplr, _2695);
                            break;
                        }
                        _2714 = texture2.sample(texture2Smplr, _2695);
                        break;
                    } while(false);
                    float _2715 = _2690.x;
                    float2 _2718 = float2(_2699.x, _2695.y);
                    float4 _2731;
                    do
                    {
                        if (_591)
                        {
                            _2731 = texture0.sample(texture0Smplr, _2718);
                            break;
                        }
                        if (_1059)
                        {
                            _2731 = texture1.sample(texture1Smplr, _2718);
                            break;
                        }
                        _2731 = texture2.sample(texture2Smplr, _2718);
                        break;
                    } while(false);
                    float _2732 = _2691.x;
                    float2 _2738 = float2(_2695.x, _2699.y);
                    float4 _2751;
                    do
                    {
                        if (_591)
                        {
                            _2751 = texture0.sample(texture0Smplr, _2738);
                            break;
                        }
                        if (_1059)
                        {
                            _2751 = texture1.sample(texture1Smplr, _2738);
                            break;
                        }
                        _2751 = texture2.sample(texture2Smplr, _2738);
                        break;
                    } while(false);
                    float4 _2765;
                    do
                    {
                        if (_591)
                        {
                            _2765 = texture0.sample(texture0Smplr, _2699);
                            break;
                        }
                        if (_1059)
                        {
                            _2765 = texture1.sample(texture1Smplr, _2699);
                            break;
                        }
                        _2765 = texture2.sample(texture2Smplr, _2699);
                        break;
                    } while(false);
                    _2784 = (((_2714 * _2715) + (_2731 * _2732)) * _2690.y) + (((_2751 * _2715) + (_2765 * _2732)) * _2691.y);
                    break;
                }
                float4 _2783;
                do
                {
                    if (_591)
                    {
                        _2783 = texture0.sample(texture0Smplr, _2637);
                        break;
                    }
                    if (_1059)
                    {
                        _2783 = texture1.sample(texture1Smplr, _2637);
                        break;
                    }
                    _2783 = texture2.sample(texture2Smplr, _2637);
                    break;
                } while(false);
                _2784 = _2783;
                break;
            } while(false);
            bool _2788;
            if (_560)
            {
                _2788 = _557 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2788 = false;
            }
            if (_2788)
            {
                _2804 = mix(_2784, texture4.sample(texture4Smplr, ((_2636 + _2610) + (PixelUniforms.waterDrift.xy * (1.0 - PixelUniforms.waterFrame.x)))), float4(PixelUniforms.waterFrame.x));
                break;
            }
            _2804 = _2784;
            break;
        } while(false);
        float2 _2811 = _554 + float2(0.0, 2.0 * _2403.y);
        float4 _3005;
        do
        {
            bool _2817;
            if (_560)
            {
                _2817 = _557 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2817 = false;
            }
            float2 _2828;
            if (_2817)
            {
                _2828 = PixelUniforms.waterDrift.xy * (-PixelUniforms.waterFrame.x);
            }
            else
            {
                _2828 = float2(0.0);
            }
            float2 _2837;
            float4 _2985;
            do
            {
                _2837 = _139[PixelUniforms.waterFlags.x].xy / float2((_139[PixelUniforms.waterFlags.x].w != 0.0) ? _139[PixelUniforms.waterFlags.x].w : 1.0);
                float2 _2838 = _2837 + (_2811 + _2828);
                if (_2436)
                {
                    uint _2864;
                    uint _2865;
                    if (_591)
                    {
                        uint2 _2861 = uint2(texture0.get_width(), texture0.get_height());
                        _2864 = _2861.y;
                        _2865 = _2861.x;
                    }
                    else
                    {
                        uint _2857;
                        uint _2858;
                        if (_1059)
                        {
                            uint2 _2854 = uint2(texture1.get_width(), texture1.get_height());
                            _2857 = _2854.y;
                            _2858 = _2854.x;
                        }
                        else
                        {
                            uint2 _2849 = uint2(texture2.get_width(), texture2.get_height());
                            _2857 = _2849.y;
                            _2858 = _2849.x;
                        }
                        _2864 = _2857;
                        _2865 = _2858;
                    }
                    float2 _2868 = float2(float(_2865), float(_2864));
                    float2 _2870 = (_2838 * _2868) - float2(0.5);
                    float2 _2871 = fract(_2870);
                    float2 _2872 = _2870 - _2871;
                    float2 _2873 = _2871 * _2871;
                    float2 _2874 = _2873 * _2871;
                    float2 _2875 = _2871 * 3.0;
                    float2 _2877 = _2873 * 3.0;
                    float2 _2883 = _2874 * 3.0;
                    float2 _2885 = ((float2(4.0) - (_2873 * 6.0)) + _2883) * float2(0.16666667163372039794921875);
                    float2 _2890 = _2874 * float2(0.16666667163372039794921875);
                    float2 _2891 = ((((float2(1.0) - _2875) + _2877) - _2874) * float2(0.16666667163372039794921875)) + _2885;
                    float2 _2892 = ((((float2(1.0) + _2875) + _2877) - _2883) * float2(0.16666667163372039794921875)) + _2890;
                    float2 _2896 = ((_2872 - float2(0.5)) + (_2885 / _2891)) / _2868;
                    float2 _2900 = ((_2872 + float2(1.5)) + (_2890 / _2892)) / _2868;
                    float4 _2915;
                    do
                    {
                        if (_591)
                        {
                            _2915 = texture0.sample(texture0Smplr, _2896);
                            break;
                        }
                        if (_1059)
                        {
                            _2915 = texture1.sample(texture1Smplr, _2896);
                            break;
                        }
                        _2915 = texture2.sample(texture2Smplr, _2896);
                        break;
                    } while(false);
                    float _2916 = _2891.x;
                    float2 _2919 = float2(_2900.x, _2896.y);
                    float4 _2932;
                    do
                    {
                        if (_591)
                        {
                            _2932 = texture0.sample(texture0Smplr, _2919);
                            break;
                        }
                        if (_1059)
                        {
                            _2932 = texture1.sample(texture1Smplr, _2919);
                            break;
                        }
                        _2932 = texture2.sample(texture2Smplr, _2919);
                        break;
                    } while(false);
                    float _2933 = _2892.x;
                    float2 _2939 = float2(_2896.x, _2900.y);
                    float4 _2952;
                    do
                    {
                        if (_591)
                        {
                            _2952 = texture0.sample(texture0Smplr, _2939);
                            break;
                        }
                        if (_1059)
                        {
                            _2952 = texture1.sample(texture1Smplr, _2939);
                            break;
                        }
                        _2952 = texture2.sample(texture2Smplr, _2939);
                        break;
                    } while(false);
                    float4 _2966;
                    do
                    {
                        if (_591)
                        {
                            _2966 = texture0.sample(texture0Smplr, _2900);
                            break;
                        }
                        if (_1059)
                        {
                            _2966 = texture1.sample(texture1Smplr, _2900);
                            break;
                        }
                        _2966 = texture2.sample(texture2Smplr, _2900);
                        break;
                    } while(false);
                    _2985 = (((_2915 * _2916) + (_2932 * _2933)) * _2891.y) + (((_2952 * _2916) + (_2966 * _2933)) * _2892.y);
                    break;
                }
                float4 _2984;
                do
                {
                    if (_591)
                    {
                        _2984 = texture0.sample(texture0Smplr, _2838);
                        break;
                    }
                    if (_1059)
                    {
                        _2984 = texture1.sample(texture1Smplr, _2838);
                        break;
                    }
                    _2984 = texture2.sample(texture2Smplr, _2838);
                    break;
                } while(false);
                _2985 = _2984;
                break;
            } while(false);
            bool _2989;
            if (_560)
            {
                _2989 = _557 == PixelUniforms.waterFlags.x;
            }
            else
            {
                _2989 = false;
            }
            if (_2989)
            {
                _3005 = mix(_2985, texture4.sample(texture4Smplr, ((_2837 + _2811) + (PixelUniforms.waterDrift.xy * (1.0 - PixelUniforms.waterFrame.x)))), float4(PixelUniforms.waterFrame.x));
                break;
            }
            _3005 = _2985;
            break;
        } while(false);
        _3011 = float2(dot(_2804.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)) - _2605, dot(_3005.xyz, float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625)) - _2605);
    }
    else
    {
        _3011 = float2(0.0);
    }
    float4 _3128;
    if (PixelUniforms.waterFlags.w != 0)
    {
        float2 _3024 = _139[PixelUniforms.waterFlags.x].xy / float2((_139[PixelUniforms.waterFlags.x].w != 0.0) ? _139[PixelUniforms.waterFlags.x].w : 1.0);
        float2 _3025 = dfdx(_3024);
        float2 _3026 = dfdy(_3024);
        float3 _3030 = cross(_150, PixelUniforms.waterUp.xyz);
        float3 _3031 = cross(PixelUniforms.waterUp.xyz, _149);
        float _3032 = dot(_149, _3030);
        float3 _3090;
        if (abs(_3032) > 9.9999999600419720025001879548654e-13)
        {
            float3 _3042 = float3(_3032);
            uint _3073;
            uint _3074;
            if (_591)
            {
                uint2 _3070 = uint2(texture0.get_width(), texture0.get_height());
                _3073 = _3070.y;
                _3074 = _3070.x;
            }
            else
            {
                uint _3066;
                uint _3067;
                if (_1059)
                {
                    uint2 _3063 = uint2(texture1.get_width(), texture1.get_height());
                    _3066 = _3063.y;
                    _3067 = _3063.x;
                }
                else
                {
                    uint2 _3058 = uint2(texture2.get_width(), texture2.get_height());
                    _3066 = _3058.y;
                    _3067 = _3058.x;
                }
                _3073 = _3066;
                _3074 = _3067;
            }
            float2 _3081 = _3011 / ((float2(1.0) / precise::max(float2(float(_3074), float(_3073)), float2(1.0))) * 2.0);
            _3090 = (((((_3030 * _3025.x) + (_3031 * _3026.x)) / _3042) * _3081.x) + ((((_3030 * _3025.y) + (_3031 * _3026.y)) / _3042) * _3081.y)) * PixelUniforms.waterWave.z;
        }
        else
        {
            _3090 = float3(0.0);
        }
        float3 _3092 = fast::normalize(PixelUniforms.waterUp.xyz - _3090);
        float3 _3094 = fast::normalize(-in.in_var_TEXCOORD5.xyz);
        float3 _3099 = fast::normalize(PixelUniforms.waterSun.xyz + _3094);
        float3 _3126 = fast::clamp(_2361.xyz + (PixelUniforms.waterSunColor.xyz * ((((powr(fast::clamp(dot(_3092, _3099), 0.0, 1.0), PixelUniforms.waterWave.w) * (0.0199999995529651641845703125 + (0.980000019073486328125 * powr(1.0 - fast::clamp(dot(_3099, _3094), 0.0, 1.0), 5.0)))) * fast::clamp(dot(_3092, PixelUniforms.waterSun.xyz) * 4.0, 0.0, 1.0)) * PixelUniforms.waterSun.w) * _2362)), float3(0.0), float3(1.0));
        _3128 = float4(_3126.x, _3126.y, _3126.z, _2361.w);
    }
    else
    {
        _3128 = _2361;
    }
    float4 _3144;
    if (PixelUniforms.pixelFlags.x != 0)
    {
        float3 _3142 = mix(PixelUniforms.fogColor.xyz, _3128.xyz, float3(fast::clamp(in.in_var_TEXCOORD1.w, 0.0, 1.0)));
        _3144 = float4(_3142.x, _3142.y, _3142.z, _3128.w);
    }
    else
    {
        _3144 = _3128;
    }
    float4 _3208;
    if (PixelUniforms.water.x > 0.0)
    {
        float4 _3162 = texture2.sample(texture2Smplr, ((gl_FragCoord.xy * PixelUniforms.water.yz) + (_3011 * (PixelUniforms.water.w / precise::max(in.in_var_TEXCOORD5.z, 1.0)))));
        float3 _3163 = _3162.xyz;
        float _3176 = (0.0199999995529651641845703125 + (0.980000019073486328125 * powr(1.0 - fast::clamp(abs(dot(PixelUniforms.waterPlane.xyz, fast::normalize(-in.in_var_TEXCOORD5.xyz))), 0.0, 1.0), 5.0))) * PixelUniforms.water.x;
        float4 _3207;
        if (PixelUniforms.waterFlags.y != 0)
        {
            float _3190 = (_3144.w + _3176) - (_3144.w * _3176);
            float3 _3204;
            if (_3190 > 0.0)
            {
                _3204 = ((_3144.xyz * (_3144.w * (1.0 - _3176))) + (_3163 * _3176)) / float3(_3190);
            }
            else
            {
                _3204 = _3144.xyz;
            }
            float4 _3205 = float4(_3204.x, _3204.y, _3204.z, _3144.w);
            _3205.w = _3190;
            _3207 = _3205;
        }
        else
        {
            float3 _3185 = mix(_3144.xyz, _3163, float3(_3176));
            _3207 = float4(_3185.x, _3185.y, _3185.z, _3144.w);
        }
        _3208 = _3207;
    }
    else
    {
        _3208 = _3144;
    }
    float4 _3266;
    if (PixelUniforms.coverage.z != 0)
    {
        float _3238 = fast::clamp(((PixelUniforms.soft.y / (texture3.read(uint2(int3(int2(gl_FragCoord.xy), 0).xy), 0).x - PixelUniforms.soft.x)) - (PixelUniforms.soft.y / (gl_FragCoord.z - PixelUniforms.soft.x))) * PixelUniforms.soft.z, 0.0, 1.0);
        float4 _3265;
        if (PixelUniforms.coverage.z == 1)
        {
            float4 _3264 = _3208;
            _3264.w = _3208.w * _3238;
            _3265 = _3264;
        }
        else
        {
            float4 _3261;
            if (PixelUniforms.coverage.z == 2)
            {
                _3261 = _3208 * _3238;
            }
            else
            {
                float4 _3259;
                if (PixelUniforms.coverage.z == 3)
                {
                    float3 _3257 = mix(float3(1.0), _3208.xyz, float3(_3238));
                    _3259 = float4(_3257.x, _3257.y, _3257.z, _3208.w);
                }
                else
                {
                    float3 _3253 = mix(float3(0.5), _3208.xyz, float3(_3238));
                    _3259 = float4(_3253.x, _3253.y, _3253.z, _3208.w);
                }
                _3261 = _3259;
            }
            _3265 = _3261;
        }
        _3266 = _3265;
    }
    else
    {
        _3266 = _3208;
    }
    out.out_var_SV_Target = _3266;
    return out;
}

