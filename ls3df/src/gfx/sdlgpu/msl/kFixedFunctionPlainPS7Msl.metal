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
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
};

fragment PSMain_out PSMain(PSMain_in in [[stage_in]], constant type_PixelUniforms& PixelUniforms [[buffer(0)]], constant type_ShadowUniforms& ShadowUniforms [[buffer(2)]], texture2d<float> texture0 [[texture(0)]], texture2d<float> texture1 [[texture(1)]], texture2d<float> texture3 [[texture(3)]], sampler texture0Smplr [[sampler(0)]], sampler texture1Smplr [[sampler(1)]], sampler texture3Smplr [[sampler(3)]])
{
    PSMain_out out = {};
    float3 _83 = dfdx(in.in_var_TEXCOORD5.xyz);
    float3 _84 = dfdy(in.in_var_TEXCOORD5.xyz);
    float4 _93 = texture0.sample(texture0Smplr, (in.in_var_TEXCOORD2.xy / float2((in.in_var_TEXCOORD2.w != 0.0) ? in.in_var_TEXCOORD2.w : 1.0)));
    float4 _109 = texture1.sample(texture1Smplr, (in.in_var_TEXCOORD3.xy / float2((in.in_var_TEXCOORD3.w != 0.0) ? in.in_var_TEXCOORD3.w : 1.0)));
    float4 _110 = _109 * fast::clamp(float4((_93 + in.in_var_TEXCOORD0).xyz, (_93 * in.in_var_TEXCOORD0).w), float4(0.0), float4(1.0));
    float4 _117 = fast::clamp(float4((_110 * 2.0).xyz, _110.w), float4(0.0), float4(1.0));
    float4 _127;
    if (PixelUniforms.pixelFlags.y != 0)
    {
        float3 _125 = fast::clamp(_117.xyz + in.in_var_TEXCOORD1.xyz, float3(0.0), float3(1.0));
        _127 = float4(_125.x, _125.y, _125.z, _117.w);
    }
    else
    {
        _127 = _117;
    }
    float _129 = fwidth(_127.w);
    float4 _181;
    if (PixelUniforms.coverage.x != 0)
    {
        float _176 = fast::clamp(((_127.w - (float(PixelUniforms.pixelFlags.w) * 0.0039215688593685626983642578125)) / precise::max(_129, 9.9999997473787516355514526367188e-05)) + 0.5, 0.0, 1.0);
        float4 _177 = _127;
        _177.w = _176;
        if (_176 <= 0.0)
        {
            discard_fragment();
        }
        _181 = _177;
    }
    else
    {
        bool _165;
        if (PixelUniforms.pixelFlags.z != 0)
        {
            int _147 = int(floor((fast::clamp(_127.w, 0.0, 1.0) * 255.0) + 0.5));
            bool _163;
            switch (PixelUniforms.pixelFlags.z)
            {
                case 1:
                {
                    _163 = false;
                    break;
                }
                case 2:
                {
                    _163 = _147 < PixelUniforms.pixelFlags.w;
                    break;
                }
                case 3:
                {
                    _163 = _147 == PixelUniforms.pixelFlags.w;
                    break;
                }
                case 4:
                {
                    _163 = _147 <= PixelUniforms.pixelFlags.w;
                    break;
                }
                case 5:
                {
                    _163 = _147 > PixelUniforms.pixelFlags.w;
                    break;
                }
                case 6:
                {
                    _163 = _147 != PixelUniforms.pixelFlags.w;
                    break;
                }
                case 7:
                {
                    _163 = _147 >= PixelUniforms.pixelFlags.w;
                    break;
                }
                default:
                {
                    _163 = true;
                    break;
                }
            }
            _165 = !_163;
        }
        else
        {
            _165 = false;
        }
        if (_165)
        {
            discard_fragment();
        }
        _181 = _127;
    }
    float _446;
    do
    {
        float4 _187 = float4(in.in_var_TEXCOORD5.xyz, 1.0);
        float _196 = dot(_187, PixelUniforms.shadowRows[2]);
        float3 _197 = float3(dot(_187, PixelUniforms.shadowRows[0]), dot(_187, PixelUniforms.shadowRows[1]), _196);
        float3 _206 = floor((_197 * ShadowUniforms.sliceScale.xyz) + ShadowUniforms.sliceOffset.xyz);
        float _207 = _206.x;
        bool _213;
        if ((isunordered(_207, 0.0) || _207 >= 0.0))
        {
            _213 = _206.y < 0.0;
        }
        else
        {
            _213 = true;
        }
        bool _219;
        if (!_213)
        {
            _219 = _206.z < 0.0;
        }
        else
        {
            _219 = true;
        }
        bool _224;
        if (!_219)
        {
            _224 = _207 > 23.0;
        }
        else
        {
            _224 = true;
        }
        bool _230;
        if (!_224)
        {
            _230 = _206.y > 23.0;
        }
        else
        {
            _230 = true;
        }
        bool _236;
        if (!_230)
        {
            _236 = _206.z > 23.0;
        }
        else
        {
            _236 = true;
        }
        if (_236)
        {
            _446 = 1.0;
            break;
        }
        int _239 = int(_207);
        int _243 = int(_206.y);
        int _247 = int(_206.z);
        int _257 = ((PixelUniforms.shadow.y & ShadowUniforms.slicesXY[_239].x) & ShadowUniforms.slicesXY[_243].z) & ShadowUniforms.slicesZ[_247].x;
        int _265 = ((PixelUniforms.shadow.z & ShadowUniforms.slicesXY[_239].y) & ShadowUniforms.slicesXY[_243].w) & ShadowUniforms.slicesZ[_247].y;
        float3 _266 = cross(_83, _84);
        float _267 = dot(_266, _266);
        float3 _275;
        if (_267 > 0.0)
        {
            _275 = _266 * (1.0 / sqrt(_267));
        }
        else
        {
            _275 = float3(0.0);
        }
        float3 _281;
        if (dot(_275, in.in_var_TEXCOORD5.xyz) > 0.0)
        {
            _281 = -_275;
        }
        else
        {
            _281 = _275;
        }
        float _283 = dot(_281, PixelUniforms.shadowRows[2].xyz);
        float _292 = ((_196 - ShadowUniforms.sun.y) * ShadowUniforms.sun.z) - ShadowUniforms.sun.w;
        float _294;
        _294 = 1.0;
        float _295;
        int _298;
        int _300;
        int _297 = _265;
        int _299 = _257;
        for (;;)
        {
            bool _307;
            if (_299 == 0)
            {
                _307 = _297 != 0;
            }
            else
            {
                _307 = true;
            }
            if (_307)
            {
                int _324;
                if (_299 != 0)
                {
                    _298 = _297;
                    _300 = _299 & (_299 - 1);
                    _324 = int(spvFindLSB(uint(_299)));
                }
                else
                {
                    _298 = _297 & (_297 - 1);
                    _300 = _299;
                    _324 = 32 + int(spvFindLSB(uint(_297)));
                }
                float2 _333 = (_197.xy * ShadowUniforms.casterMap[_324].xy) + ShadowUniforms.casterMap[_324].zw;
                float _334 = _333.x;
                bool _342;
                if ((isunordered(_334, ShadowUniforms.casterTile[_324].x) || _334 >= ShadowUniforms.casterTile[_324].x))
                {
                    _342 = _333.y < ShadowUniforms.casterTile[_324].y;
                }
                else
                {
                    _342 = true;
                }
                bool _348;
                if (!_342)
                {
                    _348 = _334 > ShadowUniforms.casterTile[_324].z;
                }
                else
                {
                    _348 = true;
                }
                bool _355;
                if (!_348)
                {
                    _355 = _333.y > ShadowUniforms.casterTile[_324].w;
                }
                else
                {
                    _355 = true;
                }
                if (_355)
                {
                    _295 = _294;
                    _294 = _295;
                    _297 = _298;
                    _299 = _300;
                    continue;
                }
                float _363 = (_196 - ShadowUniforms.casterFade[_324].x) * ShadowUniforms.casterFade[_324].y;
                bool _368;
                if ((isunordered(_363, 0.0) || _363 >= 0.0))
                {
                    _368 = _363 > 1.0;
                }
                else
                {
                    _368 = true;
                }
                if (_368)
                {
                    _295 = _294;
                    _294 = _295;
                    _297 = _298;
                    _299 = _300;
                    continue;
                }
                float _379 = (ShadowUniforms.casterFade[_324].z * (1.0 - _363)) * fast::clamp(((ShadowUniforms.casterFade[_324].w - _283) * 10.0) + 0.5, 0.0, 1.0);
                if ((1.0 - _379) >= _294)
                {
                    _295 = _294;
                    _294 = _295;
                    _297 = _298;
                    _299 = _300;
                    continue;
                }
                float2 _384 = floor(_333);
                float2 _385 = _333 - _384;
                float _387;
                _387 = 0.0;
                float _388;
                for (int _390 = 0; _390 < 4; _387 = _388, _390++)
                {
                    _388 = _387;
                    float _396;
                    for (int _398 = 0; _398 < 4; _388 = _396, _398++)
                    {
                        float _441;
                        if (texture3.read(uint2(int3(int2(_384 + float2(float(_398 - 1), float(_390 - 1))), 0).xy), 0).x < _292)
                        {
                            float _422 = _385.x;
                            float _430;
                            if (_398 == 0)
                            {
                                _430 = 1.0 - _422;
                            }
                            else
                            {
                                _430 = (_398 == 3) ? _422 : 1.0;
                            }
                            float _431 = _385.y;
                            float _439;
                            if (_390 == 0)
                            {
                                _439 = 1.0 - _431;
                            }
                            else
                            {
                                _439 = (_390 == 3) ? _431 : 1.0;
                            }
                            _441 = _430 * _439;
                        }
                        else
                        {
                            _441 = 0.0;
                        }
                        _396 = _388 + _441;
                    }
                }
                _295 = precise::min(_294, 1.0 - (_379 * (_387 * 0.111111111938953399658203125)));
                _294 = _295;
                _297 = _298;
                _299 = _300;
                continue;
            }
            else
            {
                break;
            }
        }
        _446 = _294;
        break;
    } while(false);
    float3 _448 = _181.xyz * _446;
    float4 _465;
    if (PixelUniforms.pixelFlags.x != 0)
    {
        float3 _463 = mix(PixelUniforms.fogColor.xyz, _448.xyz, float3(fast::clamp(in.in_var_TEXCOORD1.w, 0.0, 1.0)));
        _465 = float4(_463.x, _463.y, _463.z, _181.w);
    }
    else
    {
        _465 = float4(_448.x, _448.y, _448.z, _181.w);
    }
    out.out_var_SV_Target = _465;
    return out;
}

