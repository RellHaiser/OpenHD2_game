#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct VSMain_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
    float gl_PointSize [[point_size]];
};

vertex VSMain_out VSMain(uint gl_VertexIndex [[vertex_id]])
{
    VSMain_out out = {};
    bool _27 = gl_VertexIndex == 1u;
    bool _29 = gl_VertexIndex == 2u;
    float _32 = 4.0;
    float _33 = 0.0;
    float _35 = 2.0;
    float _36 = 0.0;
    float _38 = 4.0;
    float _39 = 0.0;
    float _41 = 2.0;
    float _42 = 0.0;
    out.gl_Position = float4(_27 ? 3.0 : (-1.0), _29 ? (-3.0) : 1.0, 0.0, 1.0);
    out.out_var_TEXCOORD0 = float2(_27 ? 2.0 : 0.0, _29 ? 2.0 : 0.0);
    out.gl_PointSize = 1.0;
    return out;
}

