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
        float _501;
        if (in.in_var_TEXCOORD0.w != 0.0)
        {
            _501 = 1.0 / in.in_var_TEXCOORD0.w;
        }
        else
        {
            _501 = 1.0;
        }
        float4 _545 = select(float4(0.0), in.in_var_TEXCOORD3.zyxw, bool4((VertexUniforms.mode.w & 4) != 0));
        float _552;
        if (VertexUniforms.mode.z != 0)
        {
            _552 = _545.w;
        }
        else
        {
            _552 = 1.0;
        }
        _553 = float4(float2((((in.in_var_TEXCOORD0.x + 0.5) - VertexUniforms.viewport.x) * VertexUniforms.viewport.z) - 1.0, (((in.in_var_TEXCOORD0.y + 0.5) - VertexUniforms.viewport.y) * VertexUniforms.viewport.w) + 1.0) * _501, ((in.in_var_TEXCOORD0.z - VertexUniforms.pixelOffset.z) / ((VertexUniforms.pixelOffset.w != 0.0) ? VertexUniforms.pixelOffset.w : 1.0)) * _501, _501);
        _554 = float3(0.0);
        _555 = _545;
        _556 = select(float4(1.0), in.in_var_TEXCOORD2.zyxw, bool4((VertexUniforms.mode.w & 2) != 0));
        _557 = float4(0.0);
        _558 = float4(0.0);
        _559 = float3(0.0, 0.0, 1.0);
        _560 = _552;
    }
    else
    {
        float3 _145;
        float4 _146;
        float3 _147;
        if (VertexUniforms.mode.x == 2)
        {
            float4 _130 = float4(in.in_var_TEXCOORD0.xyz, 1.0);
            _145 = _130.xyz;
            _146 = float4(dot(_130, VertexUniforms.rows[0]), dot(_130, VertexUniforms.rows[1]), dot(_130, VertexUniforms.rows[2]), dot(_130, VertexUniforms.rows[3]));
            _147 = float3(0.0, 0.0, 1.0);
        }
        else
        {
            float4 _110 = VertexUniforms.worldView * float4(in.in_var_TEXCOORD0.xyz, 1.0);
            float3 _120 = (VertexUniforms.worldView * float4(in.in_var_TEXCOORD1, 0.0)).xyz;
            float3 _126;
            if ((VertexUniforms.mode.w & 8) != 0)
            {
                _126 = fast::normalize(_120);
            }
            else
            {
                _126 = _120;
            }
            _145 = _110.xyz;
            _146 = VertexUniforms.projection * _110;
            _147 = _126;
        }
        float2 _154 = _146.xy + (VertexUniforms.pixelOffset.xy * _146.w);
        float4 _159 = float4(_145, 0.0);
        bool _167;
        if (VertexUniforms.mode.y != 0)
        {
            _167 = (VertexUniforms.mode.w & 1) != 0;
        }
        else
        {
            _167 = false;
        }
        float4 _447;
        float4 _448;
        float4 _449;
        float4 _450;
        if (_167)
        {
            float4 _443;
            float4 _444;
            float4 _445;
            float4 _446;
            if ((VertexUniforms.mode.w & 64) != 0)
            {
                _443 = in.in_var_TEXCOORD3.zyxw;
                _444 = in.in_var_TEXCOORD2.zyxw;
                _445 = float4(_145, in.in_var_TEXCOORD3.w);
                _446 = float4(_147, length(_147));
            }
            else
            {
                float4 _208;
                do
                {
                    bool _197;
                    if (VertexUniforms.lighting.materialSource.x == 1)
                    {
                        _197 = (VertexUniforms.lighting.lightCount.y & 2) != 0;
                    }
                    else
                    {
                        _197 = false;
                    }
                    if (_197)
                    {
                        _208 = in.in_var_TEXCOORD2.zyxw;
                        break;
                    }
                    bool _205;
                    if (VertexUniforms.lighting.materialSource.x == 2)
                    {
                        _205 = (VertexUniforms.lighting.lightCount.y & 4) != 0;
                    }
                    else
                    {
                        _205 = false;
                    }
                    if (_205)
                    {
                        _208 = in.in_var_TEXCOORD3.zyxw;
                        break;
                    }
                    _208 = VertexUniforms.lighting.materialDiffuse;
                    break;
                } while(false);
                float4 _231;
                do
                {
                    bool _220;
                    if (VertexUniforms.lighting.materialSource.y == 1)
                    {
                        _220 = (VertexUniforms.lighting.lightCount.y & 2) != 0;
                    }
                    else
                    {
                        _220 = false;
                    }
                    if (_220)
                    {
                        _231 = in.in_var_TEXCOORD2.zyxw;
                        break;
                    }
                    bool _228;
                    if (VertexUniforms.lighting.materialSource.y == 2)
                    {
                        _228 = (VertexUniforms.lighting.lightCount.y & 4) != 0;
                    }
                    else
                    {
                        _228 = false;
                    }
                    if (_228)
                    {
                        _231 = in.in_var_TEXCOORD3.zyxw;
                        break;
                    }
                    _231 = VertexUniforms.lighting.materialSpecular;
                    break;
                } while(false);
                float4 _254;
                do
                {
                    bool _243;
                    if (VertexUniforms.lighting.materialSource.z == 1)
                    {
                        _243 = (VertexUniforms.lighting.lightCount.y & 2) != 0;
                    }
                    else
                    {
                        _243 = false;
                    }
                    if (_243)
                    {
                        _254 = in.in_var_TEXCOORD2.zyxw;
                        break;
                    }
                    bool _251;
                    if (VertexUniforms.lighting.materialSource.z == 2)
                    {
                        _251 = (VertexUniforms.lighting.lightCount.y & 4) != 0;
                    }
                    else
                    {
                        _251 = false;
                    }
                    if (_251)
                    {
                        _254 = in.in_var_TEXCOORD3.zyxw;
                        break;
                    }
                    _254 = VertexUniforms.lighting.materialAmbient;
                    break;
                } while(false);
                float4 _277;
                do
                {
                    bool _266;
                    if (VertexUniforms.lighting.materialSource.w == 1)
                    {
                        _266 = (VertexUniforms.lighting.lightCount.y & 2) != 0;
                    }
                    else
                    {
                        _266 = false;
                    }
                    if (_266)
                    {
                        _277 = in.in_var_TEXCOORD2.zyxw;
                        break;
                    }
                    bool _274;
                    if (VertexUniforms.lighting.materialSource.w == 2)
                    {
                        _274 = (VertexUniforms.lighting.lightCount.y & 4) != 0;
                    }
                    else
                    {
                        _274 = false;
                    }
                    if (_274)
                    {
                        _277 = in.in_var_TEXCOORD3.zyxw;
                        break;
                    }
                    _277 = VertexUniforms.lighting.materialEmissive;
                    break;
                } while(false);
                float3 _282;
                float3 _285;
                float3 _287;
                _282 = float3(0.0);
                _285 = float3(0.0);
                _287 = VertexUniforms.lighting.globalAmbient.xyz;
                float3 _288;
                float3 _283;
                float3 _286;
                for (int _289 = 0; _289 < VertexUniforms.lighting.lightCount.x; _282 = _283, _285 = _286, _287 = _288, _289++)
                {
                    int _311 = int(VertexUniforms.lighting.lights[_289].att2_cosTheta_cosPhi_type.w);
                    float3 _370;
                    float _371;
                    if (_311 == 3)
                    {
                        _370 = -VertexUniforms.lighting.lights[_289].direction.xyz;
                        _371 = 1.0;
                    }
                    else
                    {
                        float3 _317 = VertexUniforms.lighting.lights[_289].position.xyz - _145;
                        float _318 = length(_317);
                        float3 _321 = _317 / float3(precise::max(_318, 9.9999996826552253889678874634872e-21));
                        float _341;
                        if (_318 > VertexUniforms.lighting.lights[_289].range_falloff_att0_att1.x)
                        {
                            _341 = 0.0;
                        }
                        else
                        {
                            float _334 = (VertexUniforms.lighting.lights[_289].range_falloff_att0_att1.z + (VertexUniforms.lighting.lights[_289].range_falloff_att0_att1.w * _318)) + ((VertexUniforms.lighting.lights[_289].att2_cosTheta_cosPhi_type.x * _318) * _318);
                            float _340;
                            if (_334 > 0.0)
                            {
                                _340 = 1.0 / _334;
                            }
                            else
                            {
                                _340 = 1.0;
                            }
                            _341 = _340;
                        }
                        float _367;
                        if (_311 == 2)
                        {
                            float _347 = dot(-_321, VertexUniforms.lighting.lights[_289].direction.xyz);
                            float _365;
                            if (_347 > VertexUniforms.lighting.lights[_289].att2_cosTheta_cosPhi_type.y)
                            {
                                _365 = 1.0;
                            }
                            else
                            {
                                float _364;
                                if (_347 <= VertexUniforms.lighting.lights[_289].att2_cosTheta_cosPhi_type.z)
                                {
                                    _364 = 0.0;
                                }
                                else
                                {
                                    _364 = powr(fast::clamp((_347 - VertexUniforms.lighting.lights[_289].att2_cosTheta_cosPhi_type.z) / (VertexUniforms.lighting.lights[_289].att2_cosTheta_cosPhi_type.y - VertexUniforms.lighting.lights[_289].att2_cosTheta_cosPhi_type.z), 0.0, 1.0), VertexUniforms.lighting.lights[_289].range_falloff_att0_att1.y);
                                }
                                _365 = _364;
                            }
                            _367 = _341 * _365;
                        }
                        else
                        {
                            _367 = _341;
                        }
                        _370 = _321;
                        _371 = _367;
                    }
                    _288 = _287 + (VertexUniforms.lighting.lights[_289].ambient.xyz * _371);
                    float _374 = dot(_147, _370);
                    if (_374 > 0.0)
                    {
                        float3 _414;
                        if ((VertexUniforms.lighting.lightCount.y & 32) != 0)
                        {
                            float3 _393;
                            if ((VertexUniforms.lighting.lightCount.y & 16) != 0)
                            {
                                _393 = fast::normalize(-_145);
                            }
                            else
                            {
                                _393 = float3(0.0, 0.0, -1.0);
                            }
                            float _396 = dot(_147, fast::normalize(_393 + _370));
                            bool _403;
                            if (_396 > 0.0)
                            {
                                _403 = VertexUniforms.lighting.materialPower.x > 0.0;
                            }
                            else
                            {
                                _403 = false;
                            }
                            float3 _413;
                            if (_403)
                            {
                                _413 = _282 + (VertexUniforms.lighting.lights[_289].specular.xyz * (powr(_396, VertexUniforms.lighting.materialPower.x) * _371));
                            }
                            else
                            {
                                _413 = _282;
                            }
                            _414 = _413;
                        }
                        else
                        {
                            _414 = _282;
                        }
                        _283 = _414;
                        _286 = _285 + (VertexUniforms.lighting.lights[_289].diffuse.xyz * (_374 * _371));
                    }
                    else
                    {
                        _283 = _282;
                        _286 = _285;
                    }
                }
                _443 = float4(fast::clamp(_231.xyz * _282, float3(0.0), float3(1.0)), 0.0);
                _444 = float4(fast::clamp(((_254.xyz * _287) + (_208.xyz * _285)) + _277.xyz, float3(0.0), float3(1.0)), fast::clamp(_208.w, 0.0, 1.0));
                _445 = _159;
                _446 = float4(0.0);
            }
            _447 = _443;
            _448 = _444;
            _449 = _445;
            _450 = _446;
        }
        else
        {
            _447 = select(float4(0.0), in.in_var_TEXCOORD3.zyxw, bool4((VertexUniforms.mode.w & 4) != 0));
            _448 = select(float4(1.0), in.in_var_TEXCOORD2.zyxw, bool4((VertexUniforms.mode.w & 2) != 0));
            _449 = _159;
            _450 = float4(0.0);
        }
        float _451 = abs(_145.z);
        float _493;
        if (VertexUniforms.mode.z == 3)
        {
            _493 = fast::clamp((VertexUniforms.fog.y - _451) * VertexUniforms.fog.w, 0.0, 1.0);
        }
        else
        {
            float _485;
            if (VertexUniforms.mode.z == 1)
            {
                _485 = fast::clamp(exp((-VertexUniforms.fog.z) * _451), 0.0, 1.0);
            }
            else
            {
                float _478;
                if (VertexUniforms.mode.z == 2)
                {
                    float _473 = VertexUniforms.fog.z * _451;
                    _478 = fast::clamp(exp((-_473) * _473), 0.0, 1.0);
                }
                else
                {
                    float _470;
                    if (VertexUniforms.mode.z == 4)
                    {
                        _470 = _447.w;
                    }
                    else
                    {
                        _470 = 1.0;
                    }
                    _478 = _470;
                }
                _485 = _478;
            }
            _493 = _485;
        }
        _553 = float4(_154.x, _154.y, _146.z, _146.w);
        _554 = _145;
        _555 = _447;
        _556 = _448;
        _557 = _449;
        _558 = _450;
        _559 = _147;
        _560 = _493;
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
        float4 _603;
        if (VertexUniforms.texGen[0].y == 2)
        {
            _603 = float4(_554, 1.0);
        }
        else
        {
            float4 _598;
            if (VertexUniforms.texGen[0].y == 3)
            {
                float3 _589 = fast::normalize(_554);
                _598 = float4(_589 - (_559 * (2.0 * dot(_589, _559))), 1.0);
            }
            else
            {
                float4 _588;
                if (VertexUniforms.texGen[0].x == 0)
                {
                    _588 = float4(in.in_var_TEXCOORD4.xy, 1.0, 1.0);
                }
                else
                {
                    _588 = float4(in.in_var_TEXCOORD5.xy, 1.0, 1.0);
                }
                _598 = _588;
            }
            _603 = _598;
        }
        _608 = _603;
    }
    int _610 = VertexUniforms.texGen[0].z & 255;
    float4 _650;
    if (_610 != 0)
    {
        float4 _623;
        if (VertexUniforms.texGen[0].y == 0)
        {
            _623 = float4(_608.xy, 1.0, 0.0);
        }
        else
        {
            _623 = _608;
        }
        float4 _626 = VertexUniforms.textureMatrix[0] * _623;
        float4 _649;
        if ((VertexUniforms.texGen[0].z & 256) != 0)
        {
            float _645;
            if (_610 == 2)
            {
                _645 = _626.y;
            }
            else
            {
                float _643;
                if (_610 == 3)
                {
                    _643 = _626.z;
                }
                else
                {
                    _643 = _626.w;
                }
                _645 = _643;
            }
            _649 = float4(_626.xy, 1.0, _645);
        }
        else
        {
            _626.w = 1.0;
            _649 = _626;
        }
        _650 = _649;
    }
    else
    {
        float4 _615 = _608;
        _615.w = 1.0;
        _650 = _615;
    }
    float4 _697;
    if (VertexUniforms.texGen[1].y == 1)
    {
        _697 = float4(_559, 1.0);
    }
    else
    {
        float4 _692;
        if (VertexUniforms.texGen[1].y == 2)
        {
            _692 = float4(_554, 1.0);
        }
        else
        {
            float4 _687;
            if (VertexUniforms.texGen[1].y == 3)
            {
                float3 _678 = fast::normalize(_554);
                _687 = float4(_678 - (_559 * (2.0 * dot(_678, _559))), 1.0);
            }
            else
            {
                float4 _677;
                if (VertexUniforms.texGen[1].x == 0)
                {
                    _677 = float4(in.in_var_TEXCOORD4.xy, 1.0, 1.0);
                }
                else
                {
                    _677 = float4(in.in_var_TEXCOORD5.xy, 1.0, 1.0);
                }
                _687 = _677;
            }
            _692 = _687;
        }
        _697 = _692;
    }
    int _699 = VertexUniforms.texGen[1].z & 255;
    float4 _739;
    if (_699 != 0)
    {
        float4 _712;
        if (VertexUniforms.texGen[1].y == 0)
        {
            _712 = float4(_697.xy, 1.0, 0.0);
        }
        else
        {
            _712 = _697;
        }
        float4 _715 = VertexUniforms.textureMatrix[1] * _712;
        float4 _738;
        if ((VertexUniforms.texGen[1].z & 256) != 0)
        {
            float _734;
            if (_699 == 2)
            {
                _734 = _715.y;
            }
            else
            {
                float _732;
                if (_699 == 3)
                {
                    _732 = _715.z;
                }
                else
                {
                    _732 = _715.w;
                }
                _734 = _732;
            }
            _738 = float4(_715.xy, 1.0, _734);
        }
        else
        {
            _715.w = 1.0;
            _738 = _715;
        }
        _739 = _738;
    }
    else
    {
        float4 _704 = _697;
        _704.w = 1.0;
        _739 = _704;
    }
    float4 _786;
    if (VertexUniforms.texGen[2].y == 1)
    {
        _786 = float4(_559, 1.0);
    }
    else
    {
        float4 _781;
        if (VertexUniforms.texGen[2].y == 2)
        {
            _781 = float4(_554, 1.0);
        }
        else
        {
            float4 _776;
            if (VertexUniforms.texGen[2].y == 3)
            {
                float3 _767 = fast::normalize(_554);
                _776 = float4(_767 - (_559 * (2.0 * dot(_767, _559))), 1.0);
            }
            else
            {
                float4 _766;
                if (VertexUniforms.texGen[2].x == 0)
                {
                    _766 = float4(in.in_var_TEXCOORD4.xy, 1.0, 1.0);
                }
                else
                {
                    _766 = float4(in.in_var_TEXCOORD5.xy, 1.0, 1.0);
                }
                _776 = _766;
            }
            _781 = _776;
        }
        _786 = _781;
    }
    int _788 = VertexUniforms.texGen[2].z & 255;
    float4 _828;
    if (_788 != 0)
    {
        float4 _801;
        if (VertexUniforms.texGen[2].y == 0)
        {
            _801 = float4(_786.xy, 1.0, 0.0);
        }
        else
        {
            _801 = _786;
        }
        float4 _804 = VertexUniforms.textureMatrix[2] * _801;
        float4 _827;
        if ((VertexUniforms.texGen[2].z & 256) != 0)
        {
            float _823;
            if (_788 == 2)
            {
                _823 = _804.y;
            }
            else
            {
                float _821;
                if (_788 == 3)
                {
                    _821 = _804.z;
                }
                else
                {
                    _821 = _804.w;
                }
                _823 = _821;
            }
            _827 = float4(_804.xy, 1.0, _823);
        }
        else
        {
            _804.w = 1.0;
            _827 = _804;
        }
        _828 = _827;
    }
    else
    {
        float4 _793 = _786;
        _793.w = 1.0;
        _828 = _793;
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

