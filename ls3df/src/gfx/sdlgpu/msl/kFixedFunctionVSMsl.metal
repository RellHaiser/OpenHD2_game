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

struct type_VertexUniforms
{
    S_lighting lighting;
    float4x4 worldView;
    float4x4 projection;
    float4x4 textureMatrix[3];
    float4 rows[4];
    float4 viewport;
    float4 pixelOffset;
    int4 mode;
    int4 texGen[3];
    float4 fog;
};

struct VSMain_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 out_var_TEXCOORD5 [[user(locn5)]];
    float4 out_var_TEXCOORD6 [[user(locn6)]];
    float4 gl_Position [[position]];
    float gl_PointSize [[point_size]];
};

struct VSMain_in
{
    float4 in_var_TEXCOORD0 [[attribute(0)]];
    float3 in_var_TEXCOORD1 [[attribute(1)]];
    float4 in_var_TEXCOORD2 [[attribute(2)]];
    float4 in_var_TEXCOORD3 [[attribute(3)]];
    float4 in_var_TEXCOORD4 [[attribute(4)]];
    float4 in_var_TEXCOORD5 [[attribute(5)]];
};

vertex VSMain_out VSMain(VSMain_in in [[stage_in]], constant type_VertexUniforms& VertexUniforms [[buffer(0)]])
{
    VSMain_out out = {};
    float4 _553;
    float3 _554;
    float4 _555;
    float4 _556;
    float4 _557;
    float4 _558;
    float3 _559;
    float _560;
    if (VertexUniforms.mode.x == 1)
    {
        float _107;
        if (in.in_var_TEXCOORD0.w != 0.0)
        {
            _107 = 1.0 / in.in_var_TEXCOORD0.w;
        }
        else
        {
            _107 = 1.0;
        }
        float4 _151 = select(float4(0.0), in.in_var_TEXCOORD3.zyxw, bool4((VertexUniforms.mode.w & 4) != 0));
        float _158;
        if (VertexUniforms.mode.z != 0)
        {
            _158 = _151.w;
        }
        else
        {
            _158 = 1.0;
        }
        _553 = float4(float2((((in.in_var_TEXCOORD0.x + 0.5) - VertexUniforms.viewport.x) * VertexUniforms.viewport.z) - 1.0, (((in.in_var_TEXCOORD0.y + 0.5) - VertexUniforms.viewport.y) * VertexUniforms.viewport.w) + 1.0) * _107, ((in.in_var_TEXCOORD0.z - VertexUniforms.pixelOffset.z) / ((VertexUniforms.pixelOffset.w != 0.0) ? VertexUniforms.pixelOffset.w : 1.0)) * _107, _107);
        _554 = float3(0.0);
        _555 = _151;
        _556 = select(float4(1.0), in.in_var_TEXCOORD2.zyxw, bool4((VertexUniforms.mode.w & 2) != 0));
        _557 = float4(0.0);
        _558 = float4(0.0);
        _559 = float3(0.0, 0.0, 1.0);
        _560 = _158;
    }
    else
    {
        float3 _204;
        float4 _205;
        float3 _206;
        if (VertexUniforms.mode.x == 2)
        {
            float4 _166 = float4(in.in_var_TEXCOORD0.xyz, 1.0);
            _204 = _166.xyz;
            _205 = float4(dot(_166, VertexUniforms.rows[0]), dot(_166, VertexUniforms.rows[1]), dot(_166, VertexUniforms.rows[2]), dot(_166, VertexUniforms.rows[3]));
            _206 = float3(0.0, 0.0, 1.0);
        }
        else
        {
            float4 _187 = VertexUniforms.worldView * float4(in.in_var_TEXCOORD0.xyz, 1.0);
            float3 _197 = (VertexUniforms.worldView * float4(in.in_var_TEXCOORD1, 0.0)).xyz;
            float3 _203;
            if ((VertexUniforms.mode.w & 8) != 0)
            {
                _203 = fast::normalize(_197);
            }
            else
            {
                _203 = _197;
            }
            _204 = _187.xyz;
            _205 = VertexUniforms.projection * _187;
            _206 = _203;
        }
        float2 _213 = _205.xy + (VertexUniforms.pixelOffset.xy * _205.w);
        float4 _218 = float4(_204, 0.0);
        bool _226;
        if (VertexUniforms.mode.y != 0)
        {
            _226 = (VertexUniforms.mode.w & 1) != 0;
        }
        else
        {
            _226 = false;
        }
        float4 _506;
        float4 _507;
        float4 _508;
        float4 _509;
        if (_226)
        {
            float4 _494;
            float4 _495;
            float4 _496;
            float4 _497;
            if ((VertexUniforms.mode.w & 64) != 0)
            {
                _494 = in.in_var_TEXCOORD3.zyxw;
                _495 = in.in_var_TEXCOORD2.zyxw;
                _496 = float4(_204, in.in_var_TEXCOORD3.w);
                _497 = float4(_206, length(_206));
            }
            else
            {
                float4 _266;
                do
                {
                    bool _255;
                    if (VertexUniforms.lighting.materialSource.x == 1)
                    {
                        _255 = (VertexUniforms.lighting.lightCount.y & 2) != 0;
                    }
                    else
                    {
                        _255 = false;
                    }
                    if (_255)
                    {
                        _266 = in.in_var_TEXCOORD2.zyxw;
                        break;
                    }
                    bool _263;
                    if (VertexUniforms.lighting.materialSource.x == 2)
                    {
                        _263 = (VertexUniforms.lighting.lightCount.y & 4) != 0;
                    }
                    else
                    {
                        _263 = false;
                    }
                    if (_263)
                    {
                        _266 = in.in_var_TEXCOORD3.zyxw;
                        break;
                    }
                    _266 = VertexUniforms.lighting.materialDiffuse;
                    break;
                } while(false);
                float4 _289;
                do
                {
                    bool _278;
                    if (VertexUniforms.lighting.materialSource.y == 1)
                    {
                        _278 = (VertexUniforms.lighting.lightCount.y & 2) != 0;
                    }
                    else
                    {
                        _278 = false;
                    }
                    if (_278)
                    {
                        _289 = in.in_var_TEXCOORD2.zyxw;
                        break;
                    }
                    bool _286;
                    if (VertexUniforms.lighting.materialSource.y == 2)
                    {
                        _286 = (VertexUniforms.lighting.lightCount.y & 4) != 0;
                    }
                    else
                    {
                        _286 = false;
                    }
                    if (_286)
                    {
                        _289 = in.in_var_TEXCOORD3.zyxw;
                        break;
                    }
                    _289 = VertexUniforms.lighting.materialSpecular;
                    break;
                } while(false);
                float4 _312;
                do
                {
                    bool _301;
                    if (VertexUniforms.lighting.materialSource.z == 1)
                    {
                        _301 = (VertexUniforms.lighting.lightCount.y & 2) != 0;
                    }
                    else
                    {
                        _301 = false;
                    }
                    if (_301)
                    {
                        _312 = in.in_var_TEXCOORD2.zyxw;
                        break;
                    }
                    bool _309;
                    if (VertexUniforms.lighting.materialSource.z == 2)
                    {
                        _309 = (VertexUniforms.lighting.lightCount.y & 4) != 0;
                    }
                    else
                    {
                        _309 = false;
                    }
                    if (_309)
                    {
                        _312 = in.in_var_TEXCOORD3.zyxw;
                        break;
                    }
                    _312 = VertexUniforms.lighting.materialAmbient;
                    break;
                } while(false);
                float4 _335;
                do
                {
                    bool _324;
                    if (VertexUniforms.lighting.materialSource.w == 1)
                    {
                        _324 = (VertexUniforms.lighting.lightCount.y & 2) != 0;
                    }
                    else
                    {
                        _324 = false;
                    }
                    if (_324)
                    {
                        _335 = in.in_var_TEXCOORD2.zyxw;
                        break;
                    }
                    bool _332;
                    if (VertexUniforms.lighting.materialSource.w == 2)
                    {
                        _332 = (VertexUniforms.lighting.lightCount.y & 4) != 0;
                    }
                    else
                    {
                        _332 = false;
                    }
                    if (_332)
                    {
                        _335 = in.in_var_TEXCOORD3.zyxw;
                        break;
                    }
                    _335 = VertexUniforms.lighting.materialEmissive;
                    break;
                } while(false);
                float3 _340;
                float3 _343;
                float3 _345;
                _340 = float3(0.0);
                _343 = float3(0.0);
                _345 = VertexUniforms.lighting.globalAmbient.xyz;
                float3 _346;
                float3 _341;
                float3 _344;
                for (int _347 = 0; _347 < VertexUniforms.lighting.lightCount.x; _340 = _341, _343 = _344, _345 = _346, _347++)
                {
                    int _369 = int(VertexUniforms.lighting.lights[_347].att2_cosTheta_cosPhi_type.w);
                    float3 _428;
                    float _429;
                    if (_369 == 3)
                    {
                        _428 = -VertexUniforms.lighting.lights[_347].direction.xyz;
                        _429 = 1.0;
                    }
                    else
                    {
                        float3 _377 = VertexUniforms.lighting.lights[_347].position.xyz - _204;
                        float _378 = length(_377);
                        float3 _381 = _377 / float3(precise::max(_378, 9.9999996826552253889678874634872e-21));
                        float _401;
                        if (_378 > VertexUniforms.lighting.lights[_347].range_falloff_att0_att1.x)
                        {
                            _401 = 0.0;
                        }
                        else
                        {
                            float _394 = (VertexUniforms.lighting.lights[_347].range_falloff_att0_att1.z + (VertexUniforms.lighting.lights[_347].range_falloff_att0_att1.w * _378)) + ((VertexUniforms.lighting.lights[_347].att2_cosTheta_cosPhi_type.x * _378) * _378);
                            float _400;
                            if (_394 > 0.0)
                            {
                                _400 = 1.0 / _394;
                            }
                            else
                            {
                                _400 = 1.0;
                            }
                            _401 = _400;
                        }
                        float _427;
                        if (_369 == 2)
                        {
                            float _407 = dot(-_381, VertexUniforms.lighting.lights[_347].direction.xyz);
                            float _425;
                            if (_407 > VertexUniforms.lighting.lights[_347].att2_cosTheta_cosPhi_type.y)
                            {
                                _425 = 1.0;
                            }
                            else
                            {
                                float _424;
                                if (_407 <= VertexUniforms.lighting.lights[_347].att2_cosTheta_cosPhi_type.z)
                                {
                                    _424 = 0.0;
                                }
                                else
                                {
                                    _424 = powr(fast::clamp((_407 - VertexUniforms.lighting.lights[_347].att2_cosTheta_cosPhi_type.z) / (VertexUniforms.lighting.lights[_347].att2_cosTheta_cosPhi_type.y - VertexUniforms.lighting.lights[_347].att2_cosTheta_cosPhi_type.z), 0.0, 1.0), VertexUniforms.lighting.lights[_347].range_falloff_att0_att1.y);
                                }
                                _425 = _424;
                            }
                            _427 = _401 * _425;
                        }
                        else
                        {
                            _427 = _401;
                        }
                        _428 = _381;
                        _429 = _427;
                    }
                    _346 = _345 + (VertexUniforms.lighting.lights[_347].ambient.xyz * _429);
                    float _432 = dot(_206, _428);
                    if (_432 > 0.0)
                    {
                        float3 _472;
                        if ((VertexUniforms.lighting.lightCount.y & 32) != 0)
                        {
                            float3 _451;
                            if ((VertexUniforms.lighting.lightCount.y & 16) != 0)
                            {
                                _451 = fast::normalize(-_204);
                            }
                            else
                            {
                                _451 = float3(0.0, 0.0, -1.0);
                            }
                            float _454 = dot(_206, fast::normalize(_451 + _428));
                            bool _461;
                            if (_454 > 0.0)
                            {
                                _461 = VertexUniforms.lighting.materialPower.x > 0.0;
                            }
                            else
                            {
                                _461 = false;
                            }
                            float3 _471;
                            if (_461)
                            {
                                _471 = _340 + (VertexUniforms.lighting.lights[_347].specular.xyz * (powr(_454, VertexUniforms.lighting.materialPower.x) * _429));
                            }
                            else
                            {
                                _471 = _340;
                            }
                            _472 = _471;
                        }
                        else
                        {
                            _472 = _340;
                        }
                        _341 = _472;
                        _344 = _343 + (VertexUniforms.lighting.lights[_347].diffuse.xyz * (_432 * _429));
                    }
                    else
                    {
                        _341 = _340;
                        _344 = _343;
                    }
                }
                _494 = float4(fast::clamp(_289.xyz * _340, float3(0.0), float3(1.0)), 0.0);
                _495 = float4(fast::clamp(((_312.xyz * _345) + (_266.xyz * _343)) + _335.xyz, float3(0.0), float3(1.0)), fast::clamp(_266.w, 0.0, 1.0));
                _496 = _218;
                _497 = float4(0.0);
            }
            _506 = _494;
            _507 = _495;
            _508 = _496;
            _509 = _497;
        }
        else
        {
            _506 = select(float4(0.0), in.in_var_TEXCOORD3.zyxw, bool4((VertexUniforms.mode.w & 4) != 0));
            _507 = select(float4(1.0), in.in_var_TEXCOORD2.zyxw, bool4((VertexUniforms.mode.w & 2) != 0));
            _508 = _218;
            _509 = float4(0.0);
        }
        float _510 = abs(_204.z);
        float _552;
        if (VertexUniforms.mode.z == 3)
        {
            _552 = fast::clamp((VertexUniforms.fog.y - _510) * VertexUniforms.fog.w, 0.0, 1.0);
        }
        else
        {
            float _551;
            if (VertexUniforms.mode.z == 1)
            {
                _551 = fast::clamp(exp((-VertexUniforms.fog.z) * _510), 0.0, 1.0);
            }
            else
            {
                float _550;
                if (VertexUniforms.mode.z == 2)
                {
                    float _540 = VertexUniforms.fog.z * _510;
                    _550 = fast::clamp(exp((-_540) * _540), 0.0, 1.0);
                }
                else
                {
                    float _549;
                    if (VertexUniforms.mode.z == 4)
                    {
                        _549 = _506.w;
                    }
                    else
                    {
                        _549 = 1.0;
                    }
                    _550 = _549;
                }
                _551 = _550;
            }
            _552 = _551;
        }
        _553 = float4(_213.x, _213.y, _205.z, _205.w);
        _554 = _204;
        _555 = _506;
        _556 = _507;
        _557 = _508;
        _558 = _509;
        _559 = _206;
        _560 = _552;
    }
    float4 _561 = _555;
    _561.w = _560;
    float4 _608;
    if (VertexUniforms.texGen[0].y == 1)
    {
        _608 = float4(_559, 1.0);
    }
    else
    {
        float4 _607;
        if (VertexUniforms.texGen[0].y == 2)
        {
            _607 = float4(_554, 1.0);
        }
        else
        {
            float4 _606;
            if (VertexUniforms.texGen[0].y == 3)
            {
                float3 _585 = fast::normalize(_554);
                _606 = float4(_585 - (_559 * (2.0 * dot(_585, _559))), 1.0);
            }
            else
            {
                float4 _605;
                if (VertexUniforms.texGen[0].x == 0)
                {
                    _605 = float4(in.in_var_TEXCOORD4.xy, 1.0, 1.0);
                }
                else
                {
                    _605 = float4(in.in_var_TEXCOORD5.xy, 1.0, 1.0);
                }
                _606 = _605;
            }
            _607 = _606;
        }
        _608 = _607;
    }
    int _610 = VertexUniforms.texGen[0].z & 255;
    float4 _650;
    if (_610 != 0)
    {
        float4 _622;
        if (VertexUniforms.texGen[0].y == 0)
        {
            _622 = float4(_608.xy, 1.0, 0.0);
        }
        else
        {
            _622 = _608;
        }
        float4 _625 = VertexUniforms.textureMatrix[0] * _622;
        float4 _648;
        if ((VertexUniforms.texGen[0].z & 256) != 0)
        {
            float _643;
            if (_610 == 2)
            {
                _643 = _625.y;
            }
            else
            {
                float _642;
                if (_610 == 3)
                {
                    _642 = _625.z;
                }
                else
                {
                    _642 = _625.w;
                }
                _643 = _642;
            }
            _648 = float4(_625.xy, 1.0, _643);
        }
        else
        {
            _625.w = 1.0;
            _648 = _625;
        }
        _650 = _648;
    }
    else
    {
        float4 _649 = _608;
        _649.w = 1.0;
        _650 = _649;
    }
    float4 _697;
    if (VertexUniforms.texGen[1].y == 1)
    {
        _697 = float4(_559, 1.0);
    }
    else
    {
        float4 _696;
        if (VertexUniforms.texGen[1].y == 2)
        {
            _696 = float4(_554, 1.0);
        }
        else
        {
            float4 _695;
            if (VertexUniforms.texGen[1].y == 3)
            {
                float3 _674 = fast::normalize(_554);
                _695 = float4(_674 - (_559 * (2.0 * dot(_674, _559))), 1.0);
            }
            else
            {
                float4 _694;
                if (VertexUniforms.texGen[1].x == 0)
                {
                    _694 = float4(in.in_var_TEXCOORD4.xy, 1.0, 1.0);
                }
                else
                {
                    _694 = float4(in.in_var_TEXCOORD5.xy, 1.0, 1.0);
                }
                _695 = _694;
            }
            _696 = _695;
        }
        _697 = _696;
    }
    int _699 = VertexUniforms.texGen[1].z & 255;
    float4 _739;
    if (_699 != 0)
    {
        float4 _711;
        if (VertexUniforms.texGen[1].y == 0)
        {
            _711 = float4(_697.xy, 1.0, 0.0);
        }
        else
        {
            _711 = _697;
        }
        float4 _714 = VertexUniforms.textureMatrix[1] * _711;
        float4 _737;
        if ((VertexUniforms.texGen[1].z & 256) != 0)
        {
            float _732;
            if (_699 == 2)
            {
                _732 = _714.y;
            }
            else
            {
                float _731;
                if (_699 == 3)
                {
                    _731 = _714.z;
                }
                else
                {
                    _731 = _714.w;
                }
                _732 = _731;
            }
            _737 = float4(_714.xy, 1.0, _732);
        }
        else
        {
            _714.w = 1.0;
            _737 = _714;
        }
        _739 = _737;
    }
    else
    {
        float4 _738 = _697;
        _738.w = 1.0;
        _739 = _738;
    }
    float4 _786;
    if (VertexUniforms.texGen[2].y == 1)
    {
        _786 = float4(_559, 1.0);
    }
    else
    {
        float4 _785;
        if (VertexUniforms.texGen[2].y == 2)
        {
            _785 = float4(_554, 1.0);
        }
        else
        {
            float4 _784;
            if (VertexUniforms.texGen[2].y == 3)
            {
                float3 _763 = fast::normalize(_554);
                _784 = float4(_763 - (_559 * (2.0 * dot(_763, _559))), 1.0);
            }
            else
            {
                float4 _783;
                if (VertexUniforms.texGen[2].x == 0)
                {
                    _783 = float4(in.in_var_TEXCOORD4.xy, 1.0, 1.0);
                }
                else
                {
                    _783 = float4(in.in_var_TEXCOORD5.xy, 1.0, 1.0);
                }
                _784 = _783;
            }
            _785 = _784;
        }
        _786 = _785;
    }
    int _788 = VertexUniforms.texGen[2].z & 255;
    float4 _828;
    if (_788 != 0)
    {
        float4 _800;
        if (VertexUniforms.texGen[2].y == 0)
        {
            _800 = float4(_786.xy, 1.0, 0.0);
        }
        else
        {
            _800 = _786;
        }
        float4 _803 = VertexUniforms.textureMatrix[2] * _800;
        float4 _826;
        if ((VertexUniforms.texGen[2].z & 256) != 0)
        {
            float _821;
            if (_788 == 2)
            {
                _821 = _803.y;
            }
            else
            {
                float _820;
                if (_788 == 3)
                {
                    _820 = _803.z;
                }
                else
                {
                    _820 = _803.w;
                }
                _821 = _820;
            }
            _826 = float4(_803.xy, 1.0, _821);
        }
        else
        {
            _803.w = 1.0;
            _826 = _803;
        }
        _828 = _826;
    }
    else
    {
        float4 _827 = _786;
        _827.w = 1.0;
        _828 = _827;
    }
    out.gl_Position = _553;
    out.out_var_TEXCOORD0 = _556;
    out.out_var_TEXCOORD1 = _561;
    out.out_var_TEXCOORD2 = _650;
    out.out_var_TEXCOORD3 = _739;
    out.out_var_TEXCOORD4 = _828;
    out.out_var_TEXCOORD5 = _557;
    out.out_var_TEXCOORD6 = _558;
    out.gl_PointSize = 1.0;
    return out;
}

