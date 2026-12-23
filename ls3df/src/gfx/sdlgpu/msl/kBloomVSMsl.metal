#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct VSMain_out
{
    float4 gl_Position [[position]];
    float gl_PointSize [[point_size]];
};

vertex VSMain_out VSMain(uint gl_VertexIndex [[vertex_id]])
{
    VSMain_out out = {};
    out.gl_Position = float4((gl_VertexIndex == 1u) ? 3.0 : (-1.0), (gl_VertexIndex == 2u) ? (-3.0) : 1.0, 0.0, 1.0);
    out.gl_PointSize = 1.0;
    return out;
}

