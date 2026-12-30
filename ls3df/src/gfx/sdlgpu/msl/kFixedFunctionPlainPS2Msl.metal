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
    float4 _67 = texture0.sample(texture0Smplr, (in.in_var_TEXCOORD2.xy / float2((in.in_var_TEXCOORD2.w != 0.0) ? in.in_var_TEXCOORD2.w : 1.0)));
    float4 _83 = texture1.sample(texture1Smplr, (in.in_var_TEXCOORD3.xy / float2((in.in_var_TEXCOORD3.w != 0.0) ? in.in_var_TEXCOORD3.w : 1.0)));
    float4 _84 = _83 * fast::clamp(float4((_67 + in.in_var_TEXCOORD0).xyz, (_67 * in.in_var_TEXCOORD0).w), float4(0.0), float4(1.0));
    float4 _91 = fast::clamp(float4((_84 * 2.0).xyz, _84.w), float4(0.0), float4(1.0));
    float4 _101;
    if (PixelUniforms.pixelFlags.y != 0)
    {
        float3 _99 = fast::clamp(_91.xyz + in.in_var_TEXCOORD1.xyz, float3(0.0), float3(1.0));
        _101 = float4(_99.x, _99.y, _99.z, _91.w);
    }
    else
    {
        _101 = _91;
    }
    float _103 = fwidth(_101.w);
    float4 _155;
    if (PixelUniforms.coverage.x != 0)
    {
        float _150 = fast::clamp(((_101.w - (float(PixelUniforms.pixelFlags.w) * 0.0039215688593685626983642578125)) / precise::max(_103, 9.9999997473787516355514526367188e-05)) + 0.5, 0.0, 1.0);
        float4 _151 = _101;
        _151.w = _150;
        if (_150 <= 0.0)
        {
            discard_fragment();
        }
        _155 = _151;
    }
    else
    {
        bool _139;
        if (PixelUniforms.pixelFlags.z != 0)
        {
            int _121 = int(floor((fast::clamp(_101.w, 0.0, 1.0) * 255.0) + 0.5));
            bool _137;
            switch (PixelUniforms.pixelFlags.z)
            {
                case 1:
                {
                    _137 = false;
                    break;
                }
                case 2:
                {
                    _137 = _121 < PixelUniforms.pixelFlags.w;
                    break;
                }
                case 3:
                {
                    _137 = _121 == PixelUniforms.pixelFlags.w;
                    break;
                }
                case 4:
                {
                    _137 = _121 <= PixelUniforms.pixelFlags.w;
                    break;
                }
                case 5:
                {
                    _137 = _121 > PixelUniforms.pixelFlags.w;
                    break;
                }
                case 6:
                {
                    _137 = _121 != PixelUniforms.pixelFlags.w;
                    break;
                }
                case 7:
                {
                    _137 = _121 >= PixelUniforms.pixelFlags.w;
                    break;
                }
                default:
                {
                    _137 = true;
                    break;
                }
            }
            _139 = !_137;
        }
        else
        {
            _139 = false;
        }
        if (_139)
        {
            discard_fragment();
        }
        _155 = _101;
    }
    float4 _171;
    if (PixelUniforms.pixelFlags.x != 0)
    {
        float3 _169 = mix(PixelUniforms.fogColor.xyz, _155.xyz, float3(fast::clamp(in.in_var_TEXCOORD1.w, 0.0, 1.0)));
        _171 = float4(_169.x, _169.y, _169.z, _155.w);
    }
    else
    {
        _171 = _155;
    }
    out.out_var_SV_Target = _171;
    return out;
}

