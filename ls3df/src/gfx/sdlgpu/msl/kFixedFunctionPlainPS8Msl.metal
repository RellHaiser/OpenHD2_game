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
    float3 _94 = dfdx(in.in_var_TEXCOORD5.xyz);
    float3 _95 = dfdy(in.in_var_TEXCOORD5.xyz);
    uint2 _105 = uint2(texture0.get_width(), texture0.get_height());
    float2 _110 = float2(float(_105.x), float(_105.y));
    float2 _112 = ((in.in_var_TEXCOORD2.xy / float2((in.in_var_TEXCOORD2.w != 0.0) ? in.in_var_TEXCOORD2.w : 1.0)) * _110) - float2(0.5);
    float2 _113 = fract(_112);
    float2 _114 = _112 - _113;
    float2 _115 = _113 * _113;
    float2 _116 = _115 * _113;
    float2 _117 = _113 * 3.0;
    float2 _119 = _115 * 3.0;
    float2 _125 = _116 * 3.0;
    float2 _127 = ((float2(4.0) - (_115 * 6.0)) + _125) * float2(0.16666667163372039794921875);
    float2 _132 = _116 * float2(0.16666667163372039794921875);
    float2 _133 = ((((float2(1.0) - _117) + _119) - _116) * float2(0.16666667163372039794921875)) + _127;
    float2 _134 = ((((float2(1.0) + _117) + _119) - _125) * float2(0.16666667163372039794921875)) + _132;
    float2 _138 = ((_114 - float2(0.5)) + (_127 / _133)) / _110;
    float2 _142 = ((_114 + float2(1.5)) + (_132 / _134)) / _110;
    float _147 = _133.x;
    float _153 = _134.x;
    float4 _169 = (((texture0.sample(texture0Smplr, _138) * _147) + (texture0.sample(texture0Smplr, float2(_142.x, _138.y)) * _153)) * _133.y) + (((texture0.sample(texture0Smplr, float2(_138.x, _142.y)) * _147) + (texture0.sample(texture0Smplr, _142) * _153)) * _134.y);
    float4 _185 = texture1.sample(texture1Smplr, (in.in_var_TEXCOORD3.xy / float2((in.in_var_TEXCOORD3.w != 0.0) ? in.in_var_TEXCOORD3.w : 1.0)));
    float4 _186 = _185 * fast::clamp(float4((_169 + in.in_var_TEXCOORD0).xyz, (_169 * in.in_var_TEXCOORD0).w), float4(0.0), float4(1.0));
    float4 _193 = fast::clamp(float4((_186 * 2.0).xyz, _186.w), float4(0.0), float4(1.0));
    float4 _203;
    if (PixelUniforms.pixelFlags.y != 0)
    {
        float3 _201 = fast::clamp(_193.xyz + in.in_var_TEXCOORD1.xyz, float3(0.0), float3(1.0));
        _203 = float4(_201.x, _201.y, _201.z, _193.w);
    }
    else
    {
        _203 = _193;
    }
    float _205 = fwidth(_203.w);
    float4 _257;
    if (PixelUniforms.coverage.x != 0)
    {
        float _252 = fast::clamp(((_203.w - (float(PixelUniforms.pixelFlags.w) * 0.0039215688593685626983642578125)) / precise::max(_205, 9.9999997473787516355514526367188e-05)) + 0.5, 0.0, 1.0);
        float4 _253 = _203;
        _253.w = _252;
        if (_252 <= 0.0)
        {
            discard_fragment();
        }
        _257 = _253;
    }
    else
    {
        bool _241;
        if (PixelUniforms.pixelFlags.z != 0)
        {
            int _223 = int(floor((fast::clamp(_203.w, 0.0, 1.0) * 255.0) + 0.5));
            bool _239;
            switch (PixelUniforms.pixelFlags.z)
            {
                case 1:
                {
                    _239 = false;
                    break;
                }
                case 2:
                {
                    _239 = _223 < PixelUniforms.pixelFlags.w;
                    break;
                }
                case 3:
                {
                    _239 = _223 == PixelUniforms.pixelFlags.w;
                    break;
                }
                case 4:
                {
                    _239 = _223 <= PixelUniforms.pixelFlags.w;
                    break;
                }
                case 5:
                {
                    _239 = _223 > PixelUniforms.pixelFlags.w;
                    break;
                }
                case 6:
                {
                    _239 = _223 != PixelUniforms.pixelFlags.w;
                    break;
                }
                case 7:
                {
                    _239 = _223 >= PixelUniforms.pixelFlags.w;
                    break;
                }
                default:
                {
                    _239 = true;
                    break;
                }
            }
            _241 = !_239;
        }
        else
        {
            _241 = false;
        }
        if (_241)
        {
            discard_fragment();
        }
        _257 = _203;
    }
    float _522;
    do
    {
        float4 _263 = float4(in.in_var_TEXCOORD5.xyz, 1.0);
        float _272 = dot(_263, PixelUniforms.shadowRows[2]);
        float3 _273 = float3(dot(_263, PixelUniforms.shadowRows[0]), dot(_263, PixelUniforms.shadowRows[1]), _272);
        float3 _282 = floor((_273 * ShadowUniforms.sliceScale.xyz) + ShadowUniforms.sliceOffset.xyz);
        float _283 = _282.x;
        bool _289;
        if ((isunordered(_283, 0.0) || _283 >= 0.0))
        {
            _289 = _282.y < 0.0;
        }
        else
        {
            _289 = true;
        }
        bool _295;
        if (!_289)
        {
            _295 = _282.z < 0.0;
        }
        else
        {
            _295 = true;
        }
        bool _300;
        if (!_295)
        {
            _300 = _283 > 23.0;
        }
        else
        {
            _300 = true;
        }
        bool _306;
        if (!_300)
        {
            _306 = _282.y > 23.0;
        }
        else
        {
            _306 = true;
        }
        bool _312;
        if (!_306)
        {
            _312 = _282.z > 23.0;
        }
        else
        {
            _312 = true;
        }
        if (_312)
        {
            _522 = 1.0;
            break;
        }
        int _315 = int(_283);
        int _319 = int(_282.y);
        int _323 = int(_282.z);
        int _333 = ((PixelUniforms.shadow.y & ShadowUniforms.slicesXY[_315].x) & ShadowUniforms.slicesXY[_319].z) & ShadowUniforms.slicesZ[_323].x;
        int _341 = ((PixelUniforms.shadow.z & ShadowUniforms.slicesXY[_315].y) & ShadowUniforms.slicesXY[_319].w) & ShadowUniforms.slicesZ[_323].y;
        float3 _342 = cross(_94, _95);
        float _343 = dot(_342, _342);
        float3 _351;
        if (_343 > 0.0)
        {
            _351 = _342 * (1.0 / sqrt(_343));
        }
        else
        {
            _351 = float3(0.0);
        }
        float3 _357;
        if (dot(_351, in.in_var_TEXCOORD5.xyz) > 0.0)
        {
            _357 = -_351;
        }
        else
        {
            _357 = _351;
        }
        float _359 = dot(_357, PixelUniforms.shadowRows[2].xyz);
        float _368 = ((_272 - ShadowUniforms.sun.y) * ShadowUniforms.sun.z) - ShadowUniforms.sun.w;
        float _370;
        _370 = 1.0;
        float _371;
        int _374;
        int _376;
        int _373 = _341;
        int _375 = _333;
        for (;;)
        {
            bool _383;
            if (_375 == 0)
            {
                _383 = _373 != 0;
            }
            else
            {
                _383 = true;
            }
            if (_383)
            {
                int _400;
                if (_375 != 0)
                {
                    _374 = _373;
                    _376 = _375 & (_375 - 1);
                    _400 = int(spvFindLSB(uint(_375)));
                }
                else
                {
                    _374 = _373 & (_373 - 1);
                    _376 = _375;
                    _400 = 32 + int(spvFindLSB(uint(_373)));
                }
                float2 _409 = (_273.xy * ShadowUniforms.casterMap[_400].xy) + ShadowUniforms.casterMap[_400].zw;
                float _410 = _409.x;
                bool _418;
                if ((isunordered(_410, ShadowUniforms.casterTile[_400].x) || _410 >= ShadowUniforms.casterTile[_400].x))
                {
                    _418 = _409.y < ShadowUniforms.casterTile[_400].y;
                }
                else
                {
                    _418 = true;
                }
                bool _424;
                if (!_418)
                {
                    _424 = _410 > ShadowUniforms.casterTile[_400].z;
                }
                else
                {
                    _424 = true;
                }
                bool _431;
                if (!_424)
                {
                    _431 = _409.y > ShadowUniforms.casterTile[_400].w;
                }
                else
                {
                    _431 = true;
                }
                if (_431)
                {
                    _371 = _370;
                    _370 = _371;
                    _373 = _374;
                    _375 = _376;
                    continue;
                }
                float _439 = (_272 - ShadowUniforms.casterFade[_400].x) * ShadowUniforms.casterFade[_400].y;
                bool _444;
                if ((isunordered(_439, 0.0) || _439 >= 0.0))
                {
                    _444 = _439 > 1.0;
                }
                else
                {
                    _444 = true;
                }
                if (_444)
                {
                    _371 = _370;
                    _370 = _371;
                    _373 = _374;
                    _375 = _376;
                    continue;
                }
                float _455 = (ShadowUniforms.casterFade[_400].z * (1.0 - _439)) * fast::clamp(((ShadowUniforms.casterFade[_400].w - _359) * 10.0) + 0.5, 0.0, 1.0);
                if ((1.0 - _455) >= _370)
                {
                    _371 = _370;
                    _370 = _371;
                    _373 = _374;
                    _375 = _376;
                    continue;
                }
                float2 _460 = floor(_409);
                float2 _461 = _409 - _460;
                float _463;
                _463 = 0.0;
                float _464;
                for (int _466 = 0; _466 < 4; _463 = _464, _466++)
                {
                    _464 = _463;
                    float _472;
                    for (int _474 = 0; _474 < 4; _464 = _472, _474++)
                    {
                        float _517;
                        if (texture3.read(uint2(int3(int2(_460 + float2(float(_474 - 1), float(_466 - 1))), 0).xy), 0).x < _368)
                        {
                            float _498 = _461.x;
                            float _506;
                            if (_474 == 0)
                            {
                                _506 = 1.0 - _498;
                            }
                            else
                            {
                                _506 = (_474 == 3) ? _498 : 1.0;
                            }
                            float _507 = _461.y;
                            float _515;
                            if (_466 == 0)
                            {
                                _515 = 1.0 - _507;
                            }
                            else
                            {
                                _515 = (_466 == 3) ? _507 : 1.0;
                            }
                            _517 = _506 * _515;
                        }
                        else
                        {
                            _517 = 0.0;
                        }
                        _472 = _464 + _517;
                    }
                }
                _371 = precise::min(_370, 1.0 - (_455 * (_463 * 0.111111111938953399658203125)));
                _370 = _371;
                _373 = _374;
                _375 = _376;
                continue;
            }
            else
            {
                break;
            }
        }
        _522 = _370;
        break;
    } while(false);
    float3 _524 = _257.xyz * _522;
    float4 _541;
    if (PixelUniforms.pixelFlags.x != 0)
    {
        float3 _539 = mix(PixelUniforms.fogColor.xyz, _524.xyz, float3(fast::clamp(in.in_var_TEXCOORD1.w, 0.0, 1.0)));
        _541 = float4(_539.x, _539.y, _539.z, _257.w);
    }
    else
    {
        _541 = float4(_524.x, _524.y, _524.z, _257.w);
    }
    out.out_var_SV_Target = _541;
    return out;
}

