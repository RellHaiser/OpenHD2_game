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
};

fragment PSMain_out PSMain(PSMain_in in [[stage_in]], constant type_PixelUniforms& PixelUniforms [[buffer(0)]], texture2d<float> texture0 [[texture(0)]], sampler texture0Smplr [[sampler(0)]])
{
    PSMain_out out = {};
    float4 _64 = texture0.sample(texture0Smplr, (in.in_var_TEXCOORD2.xy / float2((in.in_var_TEXCOORD2.w != 0.0) ? in.in_var_TEXCOORD2.w : 1.0)));
    float4 _65 = _64 * in.in_var_TEXCOORD0;
    float4 _72 = fast::clamp(float4((_65 * 2.0).xyz, _65.w), float4(0.0), float4(1.0));
    float4 _82;
    if (PixelUniforms.pixelFlags.y != 0)
    {
        float3 _80 = fast::clamp(_72.xyz + in.in_var_TEXCOORD1.xyz, float3(0.0), float3(1.0));
        _82 = float4(_80.x, _80.y, _80.z, _72.w);
    }
    else
    {
        _82 = _72;
    }
    float _84 = fwidth(_82.w);
    float4 _136;
    if (PixelUniforms.coverage.x != 0)
    {
        float _131 = fast::clamp(((_82.w - (float(PixelUniforms.pixelFlags.w) * 0.0039215688593685626983642578125)) / precise::max(_84, 9.9999997473787516355514526367188e-05)) + 0.5, 0.0, 1.0);
        float4 _132 = _82;
        _132.w = _131;
        if (_131 <= 0.0)
        {
            discard_fragment();
        }
        _136 = _132;
    }
    else
    {
        bool _120;
        if (PixelUniforms.pixelFlags.z != 0)
        {
            int _102 = int(floor((fast::clamp(_82.w, 0.0, 1.0) * 255.0) + 0.5));
            bool _118;
            switch (PixelUniforms.pixelFlags.z)
            {
                case 1:
                {
                    _118 = false;
                    break;
                }
                case 2:
                {
                    _118 = _102 < PixelUniforms.pixelFlags.w;
                    break;
                }
                case 3:
                {
                    _118 = _102 == PixelUniforms.pixelFlags.w;
                    break;
                }
                case 4:
                {
                    _118 = _102 <= PixelUniforms.pixelFlags.w;
                    break;
                }
                case 5:
                {
                    _118 = _102 > PixelUniforms.pixelFlags.w;
                    break;
                }
                case 6:
                {
                    _118 = _102 != PixelUniforms.pixelFlags.w;
                    break;
                }
                case 7:
                {
                    _118 = _102 >= PixelUniforms.pixelFlags.w;
                    break;
                }
                default:
                {
                    _118 = true;
                    break;
                }
            }
            _120 = !_118;
        }
        else
        {
            _120 = false;
        }
        if (_120)
        {
            discard_fragment();
        }
        _136 = _82;
    }
    float4 _152;
    if (PixelUniforms.pixelFlags.x != 0)
    {
        float3 _150 = mix(PixelUniforms.fogColor.xyz, _136.xyz, float3(fast::clamp(in.in_var_TEXCOORD1.w, 0.0, 1.0)));
        _152 = float4(_150.x, _150.y, _150.z, _136.w);
    }
    else
    {
        _152 = _136;
    }
    out.out_var_SV_Target = _152;
    return out;
}

