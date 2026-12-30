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

constant float _66 = {};
constant float _68 = {};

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
};

fragment PSMain_out PSMain(PSMain_in in [[stage_in]], constant type_PixelUniforms& PixelUniforms [[buffer(0)]], texture2d<float> texture0 [[texture(0)]], texture2d<float> texture1 [[texture(1)]], texture2d<float> texture2 [[texture(2)]], sampler texture0Smplr [[sampler(0)]], sampler texture1Smplr [[sampler(1)]], sampler texture2Smplr [[sampler(2)]])
{
    PSMain_out out = {};
    float4 _79 = float4(in.in_var_TEXCOORD1.xyz, 1.0);
    float4 _91 = texture0.sample(texture0Smplr, (in.in_var_TEXCOORD2.xy / float2((in.in_var_TEXCOORD2.w != 0.0) ? in.in_var_TEXCOORD2.w : 1.0)));
    int _93 = PixelUniforms.colorStage[0].y & 15;
    bool _100;
    if (_93 != 2)
    {
        _100 = (PixelUniforms.colorStage[0].z & 15) == 2;
    }
    else
    {
        _100 = true;
    }
    bool _118;
    if (!_100)
    {
        bool _117;
        if (PixelUniforms.alphaStage[0].x != 1)
        {
            bool _116;
            if ((PixelUniforms.alphaStage[0].y & 15) != 2)
            {
                _116 = (PixelUniforms.alphaStage[0].z & 15) == 2;
            }
            else
            {
                _116 = true;
            }
            _117 = _116;
        }
        else
        {
            _117 = false;
        }
        _118 = _117;
    }
    else
    {
        _118 = true;
    }
    bool _127;
    if (PixelUniforms.colorStage[0].x != 1)
    {
        _127 = !((PixelUniforms.colorStage[0].w == 0) ? _118 : false);
    }
    else
    {
        _127 = false;
    }
    bool _135;
    if (_127)
    {
        bool _134;
        if (PixelUniforms.colorStage[0].x != 22)
        {
            _134 = PixelUniforms.colorStage[0].x == 23;
        }
        else
        {
            _134 = true;
        }
        _135 = _134;
    }
    else
    {
        _135 = false;
    }
    bool _139;
    if (_127)
    {
        _139 = !_135;
    }
    else
    {
        _139 = false;
    }
    float4 _420;
    if (_139)
    {
        float4 _151;
        switch (_93)
        {
            case 0:
            {
                _151 = in.in_var_TEXCOORD0;
                break;
            }
            case 1:
            {
                _151 = in.in_var_TEXCOORD0;
                break;
            }
            case 2:
            {
                _151 = _91;
                break;
            }
            case 3:
            {
                _151 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _151 = _79;
                break;
            }
            default:
            {
                _151 = float4(0.0);
                break;
            }
        }
        float4 _157;
        if ((PixelUniforms.colorStage[0].y & 32) != 0)
        {
            _157 = _151.wwww;
        }
        else
        {
            _157 = _151;
        }
        float4 _163;
        if ((PixelUniforms.colorStage[0].y & 16) != 0)
        {
            _163 = float4(1.0) - _157;
        }
        else
        {
            _163 = _157;
        }
        float4 _175;
        switch (PixelUniforms.colorStage[0].z & 15)
        {
            case 0:
            {
                _175 = in.in_var_TEXCOORD0;
                break;
            }
            case 1:
            {
                _175 = in.in_var_TEXCOORD0;
                break;
            }
            case 2:
            {
                _175 = _91;
                break;
            }
            case 3:
            {
                _175 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _175 = _79;
                break;
            }
            default:
            {
                _175 = float4(0.0);
                break;
            }
        }
        float4 _181;
        if ((PixelUniforms.colorStage[0].z & 32) != 0)
        {
            _181 = _175.wwww;
        }
        else
        {
            _181 = _175;
        }
        float4 _187;
        if ((PixelUniforms.colorStage[0].z & 16) != 0)
        {
            _187 = float4(1.0) - _181;
        }
        else
        {
            _187 = _181;
        }
        float4 _290;
        switch (PixelUniforms.colorStage[0].x)
        {
            case 2:
            {
                _290 = _163;
                break;
            }
            case 3:
            {
                _290 = _187;
                break;
            }
            case 4:
            {
                _290 = _163 * _187;
                break;
            }
            case 5:
            {
                _290 = (_163 * _187) * 2.0;
                break;
            }
            case 6:
            {
                _290 = (_163 * _187) * 4.0;
                break;
            }
            case 7:
            {
                _290 = _163 + _187;
                break;
            }
            case 8:
            {
                _290 = (_163 + _187) - float4(0.5);
                break;
            }
            case 9:
            {
                _290 = ((_163 + _187) - float4(0.5)) * 2.0;
                break;
            }
            case 10:
            {
                _290 = _163 - _187;
                break;
            }
            case 11:
            {
                _290 = (_163 + _187) - (_163 * _187);
                break;
            }
            case 12:
            {
                _290 = mix(_187, _163, float4(in.in_var_TEXCOORD0.w));
                break;
            }
            case 13:
            {
                _290 = mix(_187, _163, float4(_91.w));
                break;
            }
            case 14:
            {
                _290 = mix(_187, _163, float4(PixelUniforms.textureFactor.w));
                break;
            }
            case 15:
            {
                _290 = _163 + (_187 * (1.0 - _91.w));
                break;
            }
            case 16:
            {
                _290 = mix(_187, _163, float4(in.in_var_TEXCOORD0.w));
                break;
            }
            case 18:
            {
                _290 = float4(_163.xyz + (_187.xyz * _163.w), _66);
                break;
            }
            case 19:
            {
                _290 = float4((_163.xyz * _187.xyz) + float3(_163.w), _66);
                break;
            }
            case 20:
            {
                _290 = float4((_187.xyz * (1.0 - _163.w)) + _163.xyz, _66);
                break;
            }
            case 21:
            {
                _290 = float4(((float3(1.0) - _163.xyz) * _187.xyz) + float3(_163.w), _66);
                break;
            }
            case 24:
            {
                _290 = float4(fast::clamp(dot(_163.xyz - float3(0.5), _187.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                break;
            }
            default:
            {
                _290 = in.in_var_TEXCOORD0;
                break;
            }
        }
        float _414;
        if (PixelUniforms.alphaStage[0].x != 1)
        {
            float4 _307;
            switch (PixelUniforms.alphaStage[0].y & 15)
            {
                case 0:
                {
                    _307 = in.in_var_TEXCOORD0;
                    break;
                }
                case 1:
                {
                    _307 = in.in_var_TEXCOORD0;
                    break;
                }
                case 2:
                {
                    _307 = _91;
                    break;
                }
                case 3:
                {
                    _307 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _307 = _79;
                    break;
                }
                default:
                {
                    _307 = float4(0.0);
                    break;
                }
            }
            float4 _313;
            if ((PixelUniforms.alphaStage[0].y & 32) != 0)
            {
                _313 = _307.wwww;
            }
            else
            {
                _313 = _307;
            }
            float4 _319;
            if ((PixelUniforms.alphaStage[0].y & 16) != 0)
            {
                _319 = float4(1.0) - _313;
            }
            else
            {
                _319 = _313;
            }
            float4 _331;
            switch (PixelUniforms.alphaStage[0].z & 15)
            {
                case 0:
                {
                    _331 = in.in_var_TEXCOORD0;
                    break;
                }
                case 1:
                {
                    _331 = in.in_var_TEXCOORD0;
                    break;
                }
                case 2:
                {
                    _331 = _91;
                    break;
                }
                case 3:
                {
                    _331 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _331 = _79;
                    break;
                }
                default:
                {
                    _331 = float4(0.0);
                    break;
                }
            }
            float4 _337;
            if ((PixelUniforms.alphaStage[0].z & 32) != 0)
            {
                _337 = _331.wwww;
            }
            else
            {
                _337 = _331;
            }
            float4 _343;
            if ((PixelUniforms.alphaStage[0].z & 16) != 0)
            {
                _343 = float4(1.0) - _337;
            }
            else
            {
                _343 = _337;
            }
            float4 _412;
            switch (PixelUniforms.alphaStage[0].x)
            {
                case 2:
                {
                    _412 = _319;
                    break;
                }
                case 3:
                {
                    _412 = _343;
                    break;
                }
                case 4:
                {
                    _412 = _319 * _343;
                    break;
                }
                case 5:
                {
                    _412 = (_319 * _343) * 2.0;
                    break;
                }
                case 6:
                {
                    _412 = (_319 * _343) * 4.0;
                    break;
                }
                case 7:
                {
                    _412 = _319 + _343;
                    break;
                }
                case 8:
                {
                    _412 = (_319 + _343) - float4(0.5);
                    break;
                }
                case 9:
                {
                    _412 = ((_319 + _343) - float4(0.5)) * 2.0;
                    break;
                }
                case 10:
                {
                    _412 = _319 - _343;
                    break;
                }
                case 11:
                {
                    _412 = (_319 + _343) - (_319 * _343);
                    break;
                }
                case 12:
                {
                    _412 = mix(_343, _319, float4(in.in_var_TEXCOORD0.w));
                    break;
                }
                case 13:
                {
                    _412 = mix(_343, _319, float4(_91.w));
                    break;
                }
                case 14:
                {
                    _412 = mix(_343, _319, float4(PixelUniforms.textureFactor.w));
                    break;
                }
                case 15:
                {
                    _412 = _319 + (_343 * (1.0 - _91.w));
                    break;
                }
                case 16:
                {
                    _412 = mix(_343, _319, float4(in.in_var_TEXCOORD0.w));
                    break;
                }
                case 18:
                {
                    _412 = float4(_68, _68, _68, _319.w);
                    break;
                }
                case 19:
                {
                    _412 = float4(_68, _68, _68, _319.w);
                    break;
                }
                case 20:
                {
                    _412 = float4(_68, _68, _68, _319.w);
                    break;
                }
                case 21:
                {
                    _412 = float4(_68, _68, _68, _319.w);
                    break;
                }
                case 24:
                {
                    _412 = float4(fast::clamp(dot(_319.xyz - float3(0.5), _343.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                    break;
                }
                default:
                {
                    _412 = in.in_var_TEXCOORD0;
                    break;
                }
            }
            _414 = _412.w;
        }
        else
        {
            _414 = in.in_var_TEXCOORD0.w;
        }
        _420 = fast::clamp(float4(_290.xyz, _414), float4(0.0), float4(1.0));
    }
    else
    {
        _420 = in.in_var_TEXCOORD0;
    }
    float2 _439;
    if (_135)
    {
        float _427 = _91.x;
        float _430 = _91.y;
        _439 = float2((PixelUniforms.bumpMatrix[0].x * _427) + (PixelUniforms.bumpMatrix[0].z * _430), (PixelUniforms.bumpMatrix[0].y * _427) + (PixelUniforms.bumpMatrix[0].w * _430));
    }
    else
    {
        _439 = float2(0.0);
    }
    float4 _452 = texture1.sample(texture1Smplr, ((in.in_var_TEXCOORD3.xy / float2((in.in_var_TEXCOORD3.w != 0.0) ? in.in_var_TEXCOORD3.w : 1.0)) + _439));
    int _454 = PixelUniforms.colorStage[1].y & 15;
    bool _461;
    if (_454 != 2)
    {
        _461 = (PixelUniforms.colorStage[1].z & 15) == 2;
    }
    else
    {
        _461 = true;
    }
    bool _479;
    if (!_461)
    {
        bool _478;
        if (PixelUniforms.alphaStage[1].x != 1)
        {
            bool _477;
            if ((PixelUniforms.alphaStage[1].y & 15) != 2)
            {
                _477 = (PixelUniforms.alphaStage[1].z & 15) == 2;
            }
            else
            {
                _477 = true;
            }
            _478 = _477;
        }
        else
        {
            _478 = false;
        }
        _479 = _478;
    }
    else
    {
        _479 = true;
    }
    bool _484;
    if (_127)
    {
        _484 = PixelUniforms.colorStage[1].x != 1;
    }
    else
    {
        _484 = false;
    }
    bool _491;
    if (_484)
    {
        _491 = !((PixelUniforms.colorStage[1].w == 0) ? _479 : false);
    }
    else
    {
        _491 = false;
    }
    bool _500;
    if (_491)
    {
        bool _499;
        if (PixelUniforms.colorStage[1].x != 22)
        {
            _499 = PixelUniforms.colorStage[1].x == 23;
        }
        else
        {
            _499 = true;
        }
        _500 = _499;
    }
    else
    {
        _500 = false;
    }
    bool _504;
    if (_491)
    {
        _504 = !_500;
    }
    else
    {
        _504 = false;
    }
    float4 _787;
    if (_504)
    {
        float4 _517;
        switch (_454)
        {
            case 0:
            {
                _517 = in.in_var_TEXCOORD0;
                break;
            }
            case 1:
            {
                _517 = _420;
                break;
            }
            case 2:
            {
                _517 = _452;
                break;
            }
            case 3:
            {
                _517 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _517 = _79;
                break;
            }
            default:
            {
                _517 = float4(0.0);
                break;
            }
        }
        float4 _523;
        if ((PixelUniforms.colorStage[1].y & 32) != 0)
        {
            _523 = _517.wwww;
        }
        else
        {
            _523 = _517;
        }
        float4 _529;
        if ((PixelUniforms.colorStage[1].y & 16) != 0)
        {
            _529 = float4(1.0) - _523;
        }
        else
        {
            _529 = _523;
        }
        float4 _541;
        switch (PixelUniforms.colorStage[1].z & 15)
        {
            case 0:
            {
                _541 = in.in_var_TEXCOORD0;
                break;
            }
            case 1:
            {
                _541 = _420;
                break;
            }
            case 2:
            {
                _541 = _452;
                break;
            }
            case 3:
            {
                _541 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _541 = _79;
                break;
            }
            default:
            {
                _541 = float4(0.0);
                break;
            }
        }
        float4 _547;
        if ((PixelUniforms.colorStage[1].z & 32) != 0)
        {
            _547 = _541.wwww;
        }
        else
        {
            _547 = _541;
        }
        float4 _553;
        if ((PixelUniforms.colorStage[1].z & 16) != 0)
        {
            _553 = float4(1.0) - _547;
        }
        else
        {
            _553 = _547;
        }
        float4 _656;
        switch (PixelUniforms.colorStage[1].x)
        {
            case 2:
            {
                _656 = _529;
                break;
            }
            case 3:
            {
                _656 = _553;
                break;
            }
            case 4:
            {
                _656 = _529 * _553;
                break;
            }
            case 5:
            {
                _656 = (_529 * _553) * 2.0;
                break;
            }
            case 6:
            {
                _656 = (_529 * _553) * 4.0;
                break;
            }
            case 7:
            {
                _656 = _529 + _553;
                break;
            }
            case 8:
            {
                _656 = (_529 + _553) - float4(0.5);
                break;
            }
            case 9:
            {
                _656 = ((_529 + _553) - float4(0.5)) * 2.0;
                break;
            }
            case 10:
            {
                _656 = _529 - _553;
                break;
            }
            case 11:
            {
                _656 = (_529 + _553) - (_529 * _553);
                break;
            }
            case 12:
            {
                _656 = mix(_553, _529, float4(in.in_var_TEXCOORD0.w));
                break;
            }
            case 13:
            {
                _656 = mix(_553, _529, float4(_452.w));
                break;
            }
            case 14:
            {
                _656 = mix(_553, _529, float4(PixelUniforms.textureFactor.w));
                break;
            }
            case 15:
            {
                _656 = _529 + (_553 * (1.0 - _452.w));
                break;
            }
            case 16:
            {
                _656 = mix(_553, _529, float4(_420.w));
                break;
            }
            case 18:
            {
                _656 = float4(_529.xyz + (_553.xyz * _529.w), _66);
                break;
            }
            case 19:
            {
                _656 = float4((_529.xyz * _553.xyz) + float3(_529.w), _66);
                break;
            }
            case 20:
            {
                _656 = float4((_553.xyz * (1.0 - _529.w)) + _529.xyz, _66);
                break;
            }
            case 21:
            {
                _656 = float4(((float3(1.0) - _529.xyz) * _553.xyz) + float3(_529.w), _66);
                break;
            }
            case 24:
            {
                _656 = float4(fast::clamp(dot(_529.xyz - float3(0.5), _553.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                break;
            }
            default:
            {
                _656 = _420;
                break;
            }
        }
        float _781;
        if (PixelUniforms.alphaStage[1].x != 1)
        {
            float4 _673;
            switch (PixelUniforms.alphaStage[1].y & 15)
            {
                case 0:
                {
                    _673 = in.in_var_TEXCOORD0;
                    break;
                }
                case 1:
                {
                    _673 = _420;
                    break;
                }
                case 2:
                {
                    _673 = _452;
                    break;
                }
                case 3:
                {
                    _673 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _673 = _79;
                    break;
                }
                default:
                {
                    _673 = float4(0.0);
                    break;
                }
            }
            float4 _679;
            if ((PixelUniforms.alphaStage[1].y & 32) != 0)
            {
                _679 = _673.wwww;
            }
            else
            {
                _679 = _673;
            }
            float4 _685;
            if ((PixelUniforms.alphaStage[1].y & 16) != 0)
            {
                _685 = float4(1.0) - _679;
            }
            else
            {
                _685 = _679;
            }
            float4 _697;
            switch (PixelUniforms.alphaStage[1].z & 15)
            {
                case 0:
                {
                    _697 = in.in_var_TEXCOORD0;
                    break;
                }
                case 1:
                {
                    _697 = _420;
                    break;
                }
                case 2:
                {
                    _697 = _452;
                    break;
                }
                case 3:
                {
                    _697 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _697 = _79;
                    break;
                }
                default:
                {
                    _697 = float4(0.0);
                    break;
                }
            }
            float4 _703;
            if ((PixelUniforms.alphaStage[1].z & 32) != 0)
            {
                _703 = _697.wwww;
            }
            else
            {
                _703 = _697;
            }
            float4 _709;
            if ((PixelUniforms.alphaStage[1].z & 16) != 0)
            {
                _709 = float4(1.0) - _703;
            }
            else
            {
                _709 = _703;
            }
            float4 _779;
            switch (PixelUniforms.alphaStage[1].x)
            {
                case 2:
                {
                    _779 = _685;
                    break;
                }
                case 3:
                {
                    _779 = _709;
                    break;
                }
                case 4:
                {
                    _779 = _685 * _709;
                    break;
                }
                case 5:
                {
                    _779 = (_685 * _709) * 2.0;
                    break;
                }
                case 6:
                {
                    _779 = (_685 * _709) * 4.0;
                    break;
                }
                case 7:
                {
                    _779 = _685 + _709;
                    break;
                }
                case 8:
                {
                    _779 = (_685 + _709) - float4(0.5);
                    break;
                }
                case 9:
                {
                    _779 = ((_685 + _709) - float4(0.5)) * 2.0;
                    break;
                }
                case 10:
                {
                    _779 = _685 - _709;
                    break;
                }
                case 11:
                {
                    _779 = (_685 + _709) - (_685 * _709);
                    break;
                }
                case 12:
                {
                    _779 = mix(_709, _685, float4(in.in_var_TEXCOORD0.w));
                    break;
                }
                case 13:
                {
                    _779 = mix(_709, _685, float4(_452.w));
                    break;
                }
                case 14:
                {
                    _779 = mix(_709, _685, float4(PixelUniforms.textureFactor.w));
                    break;
                }
                case 15:
                {
                    _779 = _685 + (_709 * (1.0 - _452.w));
                    break;
                }
                case 16:
                {
                    _779 = mix(_709, _685, float4(_420.w));
                    break;
                }
                case 18:
                {
                    _779 = float4(_68, _68, _68, _685.w);
                    break;
                }
                case 19:
                {
                    _779 = float4(_68, _68, _68, _685.w);
                    break;
                }
                case 20:
                {
                    _779 = float4(_68, _68, _68, _685.w);
                    break;
                }
                case 21:
                {
                    _779 = float4(_68, _68, _68, _685.w);
                    break;
                }
                case 24:
                {
                    _779 = float4(fast::clamp(dot(_685.xyz - float3(0.5), _709.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                    break;
                }
                default:
                {
                    _779 = _420;
                    break;
                }
            }
            _781 = _779.w;
        }
        else
        {
            _781 = _420.w;
        }
        _787 = fast::clamp(float4(_656.xyz, _781), float4(0.0), float4(1.0));
    }
    else
    {
        _787 = _420;
    }
    float2 _806;
    if (_500)
    {
        float _794 = _452.x;
        float _797 = _452.y;
        _806 = float2((PixelUniforms.bumpMatrix[1].x * _794) + (PixelUniforms.bumpMatrix[1].z * _797), (PixelUniforms.bumpMatrix[1].y * _794) + (PixelUniforms.bumpMatrix[1].w * _797));
    }
    else
    {
        _806 = float2(0.0);
    }
    float4 _819 = texture2.sample(texture2Smplr, ((in.in_var_TEXCOORD4.xy / float2((in.in_var_TEXCOORD4.w != 0.0) ? in.in_var_TEXCOORD4.w : 1.0)) + _806));
    int _821 = PixelUniforms.colorStage[2].y & 15;
    bool _828;
    if (_821 != 2)
    {
        _828 = (PixelUniforms.colorStage[2].z & 15) == 2;
    }
    else
    {
        _828 = true;
    }
    bool _846;
    if (!_828)
    {
        bool _845;
        if (PixelUniforms.alphaStage[2].x != 1)
        {
            bool _844;
            if ((PixelUniforms.alphaStage[2].y & 15) != 2)
            {
                _844 = (PixelUniforms.alphaStage[2].z & 15) == 2;
            }
            else
            {
                _844 = true;
            }
            _845 = _844;
        }
        else
        {
            _845 = false;
        }
        _846 = _845;
    }
    else
    {
        _846 = true;
    }
    bool _851;
    if (_491)
    {
        _851 = PixelUniforms.colorStage[2].x != 1;
    }
    else
    {
        _851 = false;
    }
    bool _858;
    if (_851)
    {
        _858 = !((PixelUniforms.colorStage[2].w == 0) ? _846 : false);
    }
    else
    {
        _858 = false;
    }
    bool _867;
    if (_858)
    {
        bool _866;
        if (PixelUniforms.colorStage[2].x != 22)
        {
            _866 = PixelUniforms.colorStage[2].x == 23;
        }
        else
        {
            _866 = true;
        }
        _867 = _866;
    }
    else
    {
        _867 = false;
    }
    bool _871;
    if (_858)
    {
        _871 = !_867;
    }
    else
    {
        _871 = false;
    }
    float4 _1154;
    if (_871)
    {
        float4 _884;
        switch (_821)
        {
            case 0:
            {
                _884 = in.in_var_TEXCOORD0;
                break;
            }
            case 1:
            {
                _884 = _787;
                break;
            }
            case 2:
            {
                _884 = _819;
                break;
            }
            case 3:
            {
                _884 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _884 = _79;
                break;
            }
            default:
            {
                _884 = float4(0.0);
                break;
            }
        }
        float4 _890;
        if ((PixelUniforms.colorStage[2].y & 32) != 0)
        {
            _890 = _884.wwww;
        }
        else
        {
            _890 = _884;
        }
        float4 _896;
        if ((PixelUniforms.colorStage[2].y & 16) != 0)
        {
            _896 = float4(1.0) - _890;
        }
        else
        {
            _896 = _890;
        }
        float4 _908;
        switch (PixelUniforms.colorStage[2].z & 15)
        {
            case 0:
            {
                _908 = in.in_var_TEXCOORD0;
                break;
            }
            case 1:
            {
                _908 = _787;
                break;
            }
            case 2:
            {
                _908 = _819;
                break;
            }
            case 3:
            {
                _908 = PixelUniforms.textureFactor;
                break;
            }
            case 4:
            {
                _908 = _79;
                break;
            }
            default:
            {
                _908 = float4(0.0);
                break;
            }
        }
        float4 _914;
        if ((PixelUniforms.colorStage[2].z & 32) != 0)
        {
            _914 = _908.wwww;
        }
        else
        {
            _914 = _908;
        }
        float4 _920;
        if ((PixelUniforms.colorStage[2].z & 16) != 0)
        {
            _920 = float4(1.0) - _914;
        }
        else
        {
            _920 = _914;
        }
        float4 _1023;
        switch (PixelUniforms.colorStage[2].x)
        {
            case 2:
            {
                _1023 = _896;
                break;
            }
            case 3:
            {
                _1023 = _920;
                break;
            }
            case 4:
            {
                _1023 = _896 * _920;
                break;
            }
            case 5:
            {
                _1023 = (_896 * _920) * 2.0;
                break;
            }
            case 6:
            {
                _1023 = (_896 * _920) * 4.0;
                break;
            }
            case 7:
            {
                _1023 = _896 + _920;
                break;
            }
            case 8:
            {
                _1023 = (_896 + _920) - float4(0.5);
                break;
            }
            case 9:
            {
                _1023 = ((_896 + _920) - float4(0.5)) * 2.0;
                break;
            }
            case 10:
            {
                _1023 = _896 - _920;
                break;
            }
            case 11:
            {
                _1023 = (_896 + _920) - (_896 * _920);
                break;
            }
            case 12:
            {
                _1023 = mix(_920, _896, float4(in.in_var_TEXCOORD0.w));
                break;
            }
            case 13:
            {
                _1023 = mix(_920, _896, float4(_819.w));
                break;
            }
            case 14:
            {
                _1023 = mix(_920, _896, float4(PixelUniforms.textureFactor.w));
                break;
            }
            case 15:
            {
                _1023 = _896 + (_920 * (1.0 - _819.w));
                break;
            }
            case 16:
            {
                _1023 = mix(_920, _896, float4(_787.w));
                break;
            }
            case 18:
            {
                _1023 = float4(_896.xyz + (_920.xyz * _896.w), _66);
                break;
            }
            case 19:
            {
                _1023 = float4((_896.xyz * _920.xyz) + float3(_896.w), _66);
                break;
            }
            case 20:
            {
                _1023 = float4((_920.xyz * (1.0 - _896.w)) + _896.xyz, _66);
                break;
            }
            case 21:
            {
                _1023 = float4(((float3(1.0) - _896.xyz) * _920.xyz) + float3(_896.w), _66);
                break;
            }
            case 24:
            {
                _1023 = float4(fast::clamp(dot(_896.xyz - float3(0.5), _920.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                break;
            }
            default:
            {
                _1023 = _787;
                break;
            }
        }
        float _1148;
        if (PixelUniforms.alphaStage[2].x != 1)
        {
            float4 _1040;
            switch (PixelUniforms.alphaStage[2].y & 15)
            {
                case 0:
                {
                    _1040 = in.in_var_TEXCOORD0;
                    break;
                }
                case 1:
                {
                    _1040 = _787;
                    break;
                }
                case 2:
                {
                    _1040 = _819;
                    break;
                }
                case 3:
                {
                    _1040 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1040 = _79;
                    break;
                }
                default:
                {
                    _1040 = float4(0.0);
                    break;
                }
            }
            float4 _1046;
            if ((PixelUniforms.alphaStage[2].y & 32) != 0)
            {
                _1046 = _1040.wwww;
            }
            else
            {
                _1046 = _1040;
            }
            float4 _1052;
            if ((PixelUniforms.alphaStage[2].y & 16) != 0)
            {
                _1052 = float4(1.0) - _1046;
            }
            else
            {
                _1052 = _1046;
            }
            float4 _1064;
            switch (PixelUniforms.alphaStage[2].z & 15)
            {
                case 0:
                {
                    _1064 = in.in_var_TEXCOORD0;
                    break;
                }
                case 1:
                {
                    _1064 = _787;
                    break;
                }
                case 2:
                {
                    _1064 = _819;
                    break;
                }
                case 3:
                {
                    _1064 = PixelUniforms.textureFactor;
                    break;
                }
                case 4:
                {
                    _1064 = _79;
                    break;
                }
                default:
                {
                    _1064 = float4(0.0);
                    break;
                }
            }
            float4 _1070;
            if ((PixelUniforms.alphaStage[2].z & 32) != 0)
            {
                _1070 = _1064.wwww;
            }
            else
            {
                _1070 = _1064;
            }
            float4 _1076;
            if ((PixelUniforms.alphaStage[2].z & 16) != 0)
            {
                _1076 = float4(1.0) - _1070;
            }
            else
            {
                _1076 = _1070;
            }
            float4 _1146;
            switch (PixelUniforms.alphaStage[2].x)
            {
                case 2:
                {
                    _1146 = _1052;
                    break;
                }
                case 3:
                {
                    _1146 = _1076;
                    break;
                }
                case 4:
                {
                    _1146 = _1052 * _1076;
                    break;
                }
                case 5:
                {
                    _1146 = (_1052 * _1076) * 2.0;
                    break;
                }
                case 6:
                {
                    _1146 = (_1052 * _1076) * 4.0;
                    break;
                }
                case 7:
                {
                    _1146 = _1052 + _1076;
                    break;
                }
                case 8:
                {
                    _1146 = (_1052 + _1076) - float4(0.5);
                    break;
                }
                case 9:
                {
                    _1146 = ((_1052 + _1076) - float4(0.5)) * 2.0;
                    break;
                }
                case 10:
                {
                    _1146 = _1052 - _1076;
                    break;
                }
                case 11:
                {
                    _1146 = (_1052 + _1076) - (_1052 * _1076);
                    break;
                }
                case 12:
                {
                    _1146 = mix(_1076, _1052, float4(in.in_var_TEXCOORD0.w));
                    break;
                }
                case 13:
                {
                    _1146 = mix(_1076, _1052, float4(_819.w));
                    break;
                }
                case 14:
                {
                    _1146 = mix(_1076, _1052, float4(PixelUniforms.textureFactor.w));
                    break;
                }
                case 15:
                {
                    _1146 = _1052 + (_1076 * (1.0 - _819.w));
                    break;
                }
                case 16:
                {
                    _1146 = mix(_1076, _1052, float4(_787.w));
                    break;
                }
                case 18:
                {
                    _1146 = float4(_68, _68, _68, _1052.w);
                    break;
                }
                case 19:
                {
                    _1146 = float4(_68, _68, _68, _1052.w);
                    break;
                }
                case 20:
                {
                    _1146 = float4(_68, _68, _68, _1052.w);
                    break;
                }
                case 21:
                {
                    _1146 = float4(_68, _68, _68, _1052.w);
                    break;
                }
                case 24:
                {
                    _1146 = float4(fast::clamp(dot(_1052.xyz - float3(0.5), _1076.xyz - float3(0.5)) * 4.0, 0.0, 1.0));
                    break;
                }
                default:
                {
                    _1146 = _787;
                    break;
                }
            }
            _1148 = _1146.w;
        }
        else
        {
            _1148 = _787.w;
        }
        _1154 = fast::clamp(float4(_1023.xyz, _1148), float4(0.0), float4(1.0));
    }
    else
    {
        _1154 = _787;
    }
    float4 _1164;
    if (PixelUniforms.pixelFlags.y != 0)
    {
        float3 _1162 = fast::clamp(_1154.xyz + in.in_var_TEXCOORD1.xyz, float3(0.0), float3(1.0));
        _1164 = float4(_1162.x, _1162.y, _1162.z, _1154.w);
    }
    else
    {
        _1164 = _1154;
    }
    float _1166 = fwidth(_1164.w);
    float4 _1218;
    if (PixelUniforms.coverage.x != 0)
    {
        float _1213 = fast::clamp(((_1164.w - (float(PixelUniforms.pixelFlags.w) * 0.0039215688593685626983642578125)) / precise::max(_1166, 9.9999997473787516355514526367188e-05)) + 0.5, 0.0, 1.0);
        float4 _1214 = _1164;
        _1214.w = _1213;
        if (_1213 <= 0.0)
        {
            discard_fragment();
        }
        _1218 = _1214;
    }
    else
    {
        bool _1202;
        if (PixelUniforms.pixelFlags.z != 0)
        {
            int _1184 = int(floor((fast::clamp(_1164.w, 0.0, 1.0) * 255.0) + 0.5));
            bool _1200;
            switch (PixelUniforms.pixelFlags.z)
            {
                case 1:
                {
                    _1200 = false;
                    break;
                }
                case 2:
                {
                    _1200 = _1184 < PixelUniforms.pixelFlags.w;
                    break;
                }
                case 3:
                {
                    _1200 = _1184 == PixelUniforms.pixelFlags.w;
                    break;
                }
                case 4:
                {
                    _1200 = _1184 <= PixelUniforms.pixelFlags.w;
                    break;
                }
                case 5:
                {
                    _1200 = _1184 > PixelUniforms.pixelFlags.w;
                    break;
                }
                case 6:
                {
                    _1200 = _1184 != PixelUniforms.pixelFlags.w;
                    break;
                }
                case 7:
                {
                    _1200 = _1184 >= PixelUniforms.pixelFlags.w;
                    break;
                }
                default:
                {
                    _1200 = true;
                    break;
                }
            }
            _1202 = !_1200;
        }
        else
        {
            _1202 = false;
        }
        if (_1202)
        {
            discard_fragment();
        }
        _1218 = _1164;
    }
    float4 _1234;
    if (PixelUniforms.pixelFlags.x != 0)
    {
        float3 _1232 = mix(PixelUniforms.fogColor.xyz, _1218.xyz, float3(fast::clamp(in.in_var_TEXCOORD1.w, 0.0, 1.0)));
        _1234 = float4(_1232.x, _1232.y, _1232.z, _1218.w);
    }
    else
    {
        _1234 = _1218;
    }
    out.out_var_SV_Target = _1234;
    return out;
}

