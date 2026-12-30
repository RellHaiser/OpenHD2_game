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
    float4 in_var_TEXCOORD5 [[user(locn5)]];
};

fragment PSMain_out PSMain(PSMain_in in [[stage_in]], constant type_PixelUniforms& PixelUniforms [[buffer(0)]], constant type_ShadowUniforms& ShadowUniforms [[buffer(2)]], texture2d<float> texture0 [[texture(0)]], texture2d<float> texture3 [[texture(3)]], sampler texture0Smplr [[sampler(0)]], sampler texture3Smplr [[sampler(3)]])
{
    PSMain_out out = {};
    float3 _80 = dfdx(in.in_var_TEXCOORD5.xyz);
    float3 _81 = dfdy(in.in_var_TEXCOORD5.xyz);
    float4 _90 = texture0.sample(texture0Smplr, (in.in_var_TEXCOORD2.xy / float2((in.in_var_TEXCOORD2.w != 0.0) ? in.in_var_TEXCOORD2.w : 1.0)));
    float4 _91 = _90 * in.in_var_TEXCOORD0;
    float4 _98 = fast::clamp(float4((_91 * 2.0).xyz, _91.w), float4(0.0), float4(1.0));
    float4 _108;
    if (PixelUniforms.pixelFlags.y != 0)
    {
        float3 _106 = fast::clamp(_98.xyz + in.in_var_TEXCOORD1.xyz, float3(0.0), float3(1.0));
        _108 = float4(_106.x, _106.y, _106.z, _98.w);
    }
    else
    {
        _108 = _98;
    }
    float _110 = fwidth(_108.w);
    float4 _162;
    if (PixelUniforms.coverage.x != 0)
    {
        float _157 = fast::clamp(((_108.w - (float(PixelUniforms.pixelFlags.w) * 0.0039215688593685626983642578125)) / precise::max(_110, 9.9999997473787516355514526367188e-05)) + 0.5, 0.0, 1.0);
        float4 _158 = _108;
        _158.w = _157;
        if (_157 <= 0.0)
        {
            discard_fragment();
        }
        _162 = _158;
    }
    else
    {
        bool _146;
        if (PixelUniforms.pixelFlags.z != 0)
        {
            int _128 = int(floor((fast::clamp(_108.w, 0.0, 1.0) * 255.0) + 0.5));
            bool _144;
            switch (PixelUniforms.pixelFlags.z)
            {
                case 1:
                {
                    _144 = false;
                    break;
                }
                case 2:
                {
                    _144 = _128 < PixelUniforms.pixelFlags.w;
                    break;
                }
                case 3:
                {
                    _144 = _128 == PixelUniforms.pixelFlags.w;
                    break;
                }
                case 4:
                {
                    _144 = _128 <= PixelUniforms.pixelFlags.w;
                    break;
                }
                case 5:
                {
                    _144 = _128 > PixelUniforms.pixelFlags.w;
                    break;
                }
                case 6:
                {
                    _144 = _128 != PixelUniforms.pixelFlags.w;
                    break;
                }
                case 7:
                {
                    _144 = _128 >= PixelUniforms.pixelFlags.w;
                    break;
                }
                default:
                {
                    _144 = true;
                    break;
                }
            }
            _146 = !_144;
        }
        else
        {
            _146 = false;
        }
        if (_146)
        {
            discard_fragment();
        }
        _162 = _108;
    }
    float _427;
    do
    {
        float4 _168 = float4(in.in_var_TEXCOORD5.xyz, 1.0);
        float _177 = dot(_168, PixelUniforms.shadowRows[2]);
        float3 _178 = float3(dot(_168, PixelUniforms.shadowRows[0]), dot(_168, PixelUniforms.shadowRows[1]), _177);
        float3 _187 = floor((_178 * ShadowUniforms.sliceScale.xyz) + ShadowUniforms.sliceOffset.xyz);
        float _188 = _187.x;
        bool _194;
        if ((isunordered(_188, 0.0) || _188 >= 0.0))
        {
            _194 = _187.y < 0.0;
        }
        else
        {
            _194 = true;
        }
        bool _200;
        if (!_194)
        {
            _200 = _187.z < 0.0;
        }
        else
        {
            _200 = true;
        }
        bool _205;
        if (!_200)
        {
            _205 = _188 > 23.0;
        }
        else
        {
            _205 = true;
        }
        bool _211;
        if (!_205)
        {
            _211 = _187.y > 23.0;
        }
        else
        {
            _211 = true;
        }
        bool _217;
        if (!_211)
        {
            _217 = _187.z > 23.0;
        }
        else
        {
            _217 = true;
        }
        if (_217)
        {
            _427 = 1.0;
            break;
        }
        int _220 = int(_188);
        int _224 = int(_187.y);
        int _228 = int(_187.z);
        int _238 = ((PixelUniforms.shadow.y & ShadowUniforms.slicesXY[_220].x) & ShadowUniforms.slicesXY[_224].z) & ShadowUniforms.slicesZ[_228].x;
        int _246 = ((PixelUniforms.shadow.z & ShadowUniforms.slicesXY[_220].y) & ShadowUniforms.slicesXY[_224].w) & ShadowUniforms.slicesZ[_228].y;
        float3 _247 = cross(_80, _81);
        float _248 = dot(_247, _247);
        float3 _256;
        if (_248 > 0.0)
        {
            _256 = _247 * (1.0 / sqrt(_248));
        }
        else
        {
            _256 = float3(0.0);
        }
        float3 _262;
        if (dot(_256, in.in_var_TEXCOORD5.xyz) > 0.0)
        {
            _262 = -_256;
        }
        else
        {
            _262 = _256;
        }
        float _264 = dot(_262, PixelUniforms.shadowRows[2].xyz);
        float _273 = ((_177 - ShadowUniforms.sun.y) * ShadowUniforms.sun.z) - ShadowUniforms.sun.w;
        float _275;
        _275 = 1.0;
        float _276;
        int _279;
        int _281;
        int _278 = _246;
        int _280 = _238;
        for (;;)
        {
            bool _288;
            if (_280 == 0)
            {
                _288 = _278 != 0;
            }
            else
            {
                _288 = true;
            }
            if (_288)
            {
                int _305;
                if (_280 != 0)
                {
                    _279 = _278;
                    _281 = _280 & (_280 - 1);
                    _305 = int(spvFindLSB(uint(_280)));
                }
                else
                {
                    _279 = _278 & (_278 - 1);
                    _281 = _280;
                    _305 = 32 + int(spvFindLSB(uint(_278)));
                }
                float2 _314 = (_178.xy * ShadowUniforms.casterMap[_305].xy) + ShadowUniforms.casterMap[_305].zw;
                float _315 = _314.x;
                bool _323;
                if ((isunordered(_315, ShadowUniforms.casterTile[_305].x) || _315 >= ShadowUniforms.casterTile[_305].x))
                {
                    _323 = _314.y < ShadowUniforms.casterTile[_305].y;
                }
                else
                {
                    _323 = true;
                }
                bool _329;
                if (!_323)
                {
                    _329 = _315 > ShadowUniforms.casterTile[_305].z;
                }
                else
                {
                    _329 = true;
                }
                bool _336;
                if (!_329)
                {
                    _336 = _314.y > ShadowUniforms.casterTile[_305].w;
                }
                else
                {
                    _336 = true;
                }
                if (_336)
                {
                    _276 = _275;
                    _275 = _276;
                    _278 = _279;
                    _280 = _281;
                    continue;
                }
                float _344 = (_177 - ShadowUniforms.casterFade[_305].x) * ShadowUniforms.casterFade[_305].y;
                bool _349;
                if ((isunordered(_344, 0.0) || _344 >= 0.0))
                {
                    _349 = _344 > 1.0;
                }
                else
                {
                    _349 = true;
                }
                if (_349)
                {
                    _276 = _275;
                    _275 = _276;
                    _278 = _279;
                    _280 = _281;
                    continue;
                }
                float _360 = (ShadowUniforms.casterFade[_305].z * (1.0 - _344)) * fast::clamp(((ShadowUniforms.casterFade[_305].w - _264) * 10.0) + 0.5, 0.0, 1.0);
                if ((1.0 - _360) >= _275)
                {
                    _276 = _275;
                    _275 = _276;
                    _278 = _279;
                    _280 = _281;
                    continue;
                }
                float2 _365 = floor(_314);
                float2 _366 = _314 - _365;
                float _368;
                _368 = 0.0;
                float _369;
                for (int _371 = 0; _371 < 4; _368 = _369, _371++)
                {
                    _369 = _368;
                    float _377;
                    for (int _379 = 0; _379 < 4; _369 = _377, _379++)
                    {
                        float _422;
                        if (texture3.read(uint2(int3(int2(_365 + float2(float(_379 - 1), float(_371 - 1))), 0).xy), 0).x < _273)
                        {
                            float _403 = _366.x;
                            float _411;
                            if (_379 == 0)
                            {
                                _411 = 1.0 - _403;
                            }
                            else
                            {
                                _411 = (_379 == 3) ? _403 : 1.0;
                            }
                            float _412 = _366.y;
                            float _420;
                            if (_371 == 0)
                            {
                                _420 = 1.0 - _412;
                            }
                            else
                            {
                                _420 = (_371 == 3) ? _412 : 1.0;
                            }
                            _422 = _411 * _420;
                        }
                        else
                        {
                            _422 = 0.0;
                        }
                        _377 = _369 + _422;
                    }
                }
                _276 = precise::min(_275, 1.0 - (_360 * (_368 * 0.111111111938953399658203125)));
                _275 = _276;
                _278 = _279;
                _280 = _281;
                continue;
            }
            else
            {
                break;
            }
        }
        _427 = _275;
        break;
    } while(false);
    float3 _429 = _162.xyz * _427;
    float4 _446;
    if (PixelUniforms.pixelFlags.x != 0)
    {
        float3 _444 = mix(PixelUniforms.fogColor.xyz, _429.xyz, float3(fast::clamp(in.in_var_TEXCOORD1.w, 0.0, 1.0)));
        _446 = float4(_444.x, _444.y, _444.z, _162.w);
    }
    else
    {
        _446 = float4(_429.x, _429.y, _429.z, _162.w);
    }
    out.out_var_SV_Target = _446;
    return out;
}

