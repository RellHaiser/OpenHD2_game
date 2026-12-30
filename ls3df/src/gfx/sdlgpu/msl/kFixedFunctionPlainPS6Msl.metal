#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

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
    float4 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment PSMain_out PSMain(PSMain_in in [[stage_in]], constant type_PixelUniforms& PixelUniforms [[buffer(0)]], texture2d<float> texture0 [[texture(0)]], texture2d<float> texture1 [[texture(1)]], sampler texture0Smplr [[sampler(0)]], sampler texture1Smplr [[sampler(1)]])
{
    PSMain_out out = {};
    uint2 _79 = uint2(texture0.get_width(), texture0.get_height());
    float2 _84 = float2(float(_79.x), float(_79.y));
    float2 _86 = ((in.in_var_TEXCOORD2.xy / float2((in.in_var_TEXCOORD2.w != 0.0) ? in.in_var_TEXCOORD2.w : 1.0)) * _84) - float2(0.5);
    float2 _87 = fract(_86);
    float2 _88 = _86 - _87;
    float2 _89 = _87 * _87;
    float2 _90 = _89 * _87;
    float2 _91 = _87 * 3.0;
    float2 _93 = _89 * 3.0;
    float2 _99 = _90 * 3.0;
    float2 _101 = ((float2(4.0) - (_89 * 6.0)) + _99) * float2(0.16666667163372039794921875);
    float2 _106 = _90 * float2(0.16666667163372039794921875);
    float2 _107 = ((((float2(1.0) - _91) + _93) - _90) * float2(0.16666667163372039794921875)) + _101;
    float2 _108 = ((((float2(1.0) + _91) + _93) - _99) * float2(0.16666667163372039794921875)) + _106;
    float2 _112 = ((_88 - float2(0.5)) + (_101 / _107)) / _84;
    float2 _116 = ((_88 + float2(1.5)) + (_106 / _108)) / _84;
    float _121 = _107.x;
    float _127 = _108.x;
    float4 _143 = (((texture0.sample(texture0Smplr, _112) * _121) + (texture0.sample(texture0Smplr, float2(_116.x, _112.y)) * _127)) * _107.y) + (((texture0.sample(texture0Smplr, float2(_112.x, _116.y)) * _121) + (texture0.sample(texture0Smplr, _116) * _127)) * _108.y);
    float4 _159 = texture1.sample(texture1Smplr, (in.in_var_TEXCOORD3.xy / float2((in.in_var_TEXCOORD3.w != 0.0) ? in.in_var_TEXCOORD3.w : 1.0)));
    float4 _160 = _159 * fast::clamp(float4((_143 + in.in_var_TEXCOORD0).xyz, (_143 * in.in_var_TEXCOORD0).w), float4(0.0), float4(1.0));
    float4 _167 = fast::clamp(float4((_160 * 2.0).xyz, _160.w), float4(0.0), float4(1.0));
    float4 _177;
    if (PixelUniforms.pixelFlags.y != 0)
    {
        float3 _175 = fast::clamp(_167.xyz + in.in_var_TEXCOORD1.xyz, float3(0.0), float3(1.0));
        _177 = float4(_175.x, _175.y, _175.z, _167.w);
    }
    else
    {
        _177 = _167;
    }
    float _179 = fwidth(_177.w);
    float4 _231;
    if (PixelUniforms.coverage.x != 0)
    {
        float _226 = fast::clamp(((_177.w - (float(PixelUniforms.pixelFlags.w) * 0.0039215688593685626983642578125)) / precise::max(_179, 9.9999997473787516355514526367188e-05)) + 0.5, 0.0, 1.0);
        float4 _227 = _177;
        _227.w = _226;
        if (_226 <= 0.0)
        {
            discard_fragment();
        }
        _231 = _227;
    }
    else
    {
        bool _215;
        if (PixelUniforms.pixelFlags.z != 0)
        {
            int _197 = int(floor((fast::clamp(_177.w, 0.0, 1.0) * 255.0) + 0.5));
            bool _213;
            switch (PixelUniforms.pixelFlags.z)
            {
                case 1:
                {
                    _213 = false;
                    break;
                }
                case 2:
                {
                    _213 = _197 < PixelUniforms.pixelFlags.w;
                    break;
                }
                case 3:
                {
                    _213 = _197 == PixelUniforms.pixelFlags.w;
                    break;
                }
                case 4:
                {
                    _213 = _197 <= PixelUniforms.pixelFlags.w;
                    break;
                }
                case 5:
                {
                    _213 = _197 > PixelUniforms.pixelFlags.w;
                    break;
                }
                case 6:
                {
                    _213 = _197 != PixelUniforms.pixelFlags.w;
                    break;
                }
                case 7:
                {
                    _213 = _197 >= PixelUniforms.pixelFlags.w;
                    break;
                }
                default:
                {
                    _213 = true;
                    break;
                }
            }
            _215 = !_213;
        }
        else
        {
            _215 = false;
        }
        if (_215)
        {
            discard_fragment();
        }
        _231 = _177;
    }
    float4 _247;
    if (PixelUniforms.pixelFlags.x != 0)
    {
        float3 _245 = mix(PixelUniforms.fogColor.xyz, _231.xyz, float3(fast::clamp(in.in_var_TEXCOORD1.w, 0.0, 1.0)));
        _247 = float4(_245.x, _245.y, _245.z, _231.w);
    }
    else
    {
        _247 = _231;
    }
    out.out_var_SV_Target = _247;
    return out;
}

