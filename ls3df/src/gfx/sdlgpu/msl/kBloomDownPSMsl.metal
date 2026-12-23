#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_BloomUniforms
{
    float4 size;
    float4 shape;
};

struct PSDown_out
{
    float4 out_var_SV_Target [[color(0)]];
};

fragment PSDown_out PSDown(constant type_BloomUniforms& BloomUniforms [[buffer(0)]], texture2d<float> picture [[texture(0)]], sampler pictureSmplr [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    PSDown_out out = {};
    bool _56;
    float2 _42 = gl_FragCoord.xy * BloomUniforms.size.xy;
    float _44 = -BloomUniforms.size.z;
    float _46 = -BloomUniforms.size.w;
    float3 _73;
    do
    {
        float4 _52 = picture.sample(pictureSmplr, (_42 + float2(_44, _46)), level(0.0));
        float3 _53 = _52.xyz;
        _56 = BloomUniforms.shape.x == 0.0;
        if (_56)
        {
            _73 = _53;
            break;
        }
        float _70 = fast::clamp((precise::max(_52.x, precise::max(_52.y, _52.z)) - BloomUniforms.shape.y) * BloomUniforms.shape.z, 0.0, 1.0);
        _73 = _53 * (_70 * _70);
        break;
    } while(false);
    float3 _97;
    do
    {
        float4 _79 = picture.sample(pictureSmplr, (_42 + float2(BloomUniforms.size.z, _46)), level(0.0));
        float3 _80 = _79.xyz;
        if (_56)
        {
            _97 = _80;
            break;
        }
        float _94 = fast::clamp((precise::max(_79.x, precise::max(_79.y, _79.z)) - BloomUniforms.shape.y) * BloomUniforms.shape.z, 0.0, 1.0);
        _97 = _80 * (_94 * _94);
        break;
    } while(false);
    float3 _122;
    do
    {
        float4 _104 = picture.sample(pictureSmplr, (_42 + float2(_44, BloomUniforms.size.w)), level(0.0));
        float3 _105 = _104.xyz;
        if (_56)
        {
            _122 = _105;
            break;
        }
        float _119 = fast::clamp((precise::max(_104.x, precise::max(_104.y, _104.z)) - BloomUniforms.shape.y) * BloomUniforms.shape.z, 0.0, 1.0);
        _122 = _105 * (_119 * _119);
        break;
    } while(false);
    float3 _147;
    do
    {
        float4 _129 = picture.sample(pictureSmplr, (_42 + float2(BloomUniforms.size.zw)), level(0.0));
        float3 _130 = _129.xyz;
        if (_56)
        {
            _147 = _130;
            break;
        }
        float _144 = fast::clamp((precise::max(_129.x, precise::max(_129.y, _129.z)) - BloomUniforms.shape.y) * BloomUniforms.shape.z, 0.0, 1.0);
        _147 = _130 * (_144 * _144);
        break;
    } while(false);
    float _150 = (-2.0) * BloomUniforms.size.z;
    float _151 = (-2.0) * BloomUniforms.size.w;
    float3 _175;
    do
    {
        float4 _157 = picture.sample(pictureSmplr, (_42 + float2(_150, _151)), level(0.0));
        float3 _158 = _157.xyz;
        if (_56)
        {
            _175 = _158;
            break;
        }
        float _172 = fast::clamp((precise::max(_157.x, precise::max(_157.y, _157.z)) - BloomUniforms.shape.y) * BloomUniforms.shape.z, 0.0, 1.0);
        _175 = _158 * (_172 * _172);
        break;
    } while(false);
    float _176 = 2.0 * BloomUniforms.size.z;
    float3 _200;
    do
    {
        float4 _182 = picture.sample(pictureSmplr, (_42 + float2(_176, _151)), level(0.0));
        float3 _183 = _182.xyz;
        if (_56)
        {
            _200 = _183;
            break;
        }
        float _197 = fast::clamp((precise::max(_182.x, precise::max(_182.y, _182.z)) - BloomUniforms.shape.y) * BloomUniforms.shape.z, 0.0, 1.0);
        _200 = _183 * (_197 * _197);
        break;
    } while(false);
    float _202 = 2.0 * BloomUniforms.size.w;
    float3 _226;
    do
    {
        float4 _208 = picture.sample(pictureSmplr, (_42 + float2(_150, _202)), level(0.0));
        float3 _209 = _208.xyz;
        if (_56)
        {
            _226 = _209;
            break;
        }
        float _223 = fast::clamp((precise::max(_208.x, precise::max(_208.y, _208.z)) - BloomUniforms.shape.y) * BloomUniforms.shape.z, 0.0, 1.0);
        _226 = _209 * (_223 * _223);
        break;
    } while(false);
    float3 _251;
    do
    {
        float4 _233 = picture.sample(pictureSmplr, (_42 + float2(_176, _202)), level(0.0));
        float3 _234 = _233.xyz;
        if (_56)
        {
            _251 = _234;
            break;
        }
        float _248 = fast::clamp((precise::max(_233.x, precise::max(_233.y, _233.z)) - BloomUniforms.shape.y) * BloomUniforms.shape.z, 0.0, 1.0);
        _251 = _234 * (_248 * _248);
        break;
    } while(false);
    float3 _278;
    do
    {
        float4 _260 = picture.sample(pictureSmplr, (_42 + float2(0.0, _151)), level(0.0));
        float3 _261 = _260.xyz;
        if (_56)
        {
            _278 = _261;
            break;
        }
        float _275 = fast::clamp((precise::max(_260.x, precise::max(_260.y, _260.z)) - BloomUniforms.shape.y) * BloomUniforms.shape.z, 0.0, 1.0);
        _278 = _261 * (_275 * _275);
        break;
    } while(false);
    float3 _302;
    do
    {
        float4 _284 = picture.sample(pictureSmplr, (_42 + float2(0.0, _202)), level(0.0));
        float3 _285 = _284.xyz;
        if (_56)
        {
            _302 = _285;
            break;
        }
        float _299 = fast::clamp((precise::max(_284.x, precise::max(_284.y, _284.z)) - BloomUniforms.shape.y) * BloomUniforms.shape.z, 0.0, 1.0);
        _302 = _285 * (_299 * _299);
        break;
    } while(false);
    float3 _327;
    do
    {
        float4 _309 = picture.sample(pictureSmplr, (_42 + float2(_150, 0.0)), level(0.0));
        float3 _310 = _309.xyz;
        if (_56)
        {
            _327 = _310;
            break;
        }
        float _324 = fast::clamp((precise::max(_309.x, precise::max(_309.y, _309.z)) - BloomUniforms.shape.y) * BloomUniforms.shape.z, 0.0, 1.0);
        _327 = _310 * (_324 * _324);
        break;
    } while(false);
    float3 _352;
    do
    {
        float4 _334 = picture.sample(pictureSmplr, (_42 + float2(_176, 0.0)), level(0.0));
        float3 _335 = _334.xyz;
        if (_56)
        {
            _352 = _335;
            break;
        }
        float _349 = fast::clamp((precise::max(_334.x, precise::max(_334.y, _334.z)) - BloomUniforms.shape.y) * BloomUniforms.shape.z, 0.0, 1.0);
        _352 = _335 * (_349 * _349);
        break;
    } while(false);
    float3 _377;
    do
    {
        float4 _359 = picture.sample(pictureSmplr, _42, level(0.0));
        float3 _360 = _359.xyz;
        if (_56)
        {
            _377 = _360;
            break;
        }
        float _374 = fast::clamp((precise::max(_359.x, precise::max(_359.y, _359.z)) - BloomUniforms.shape.y) * BloomUniforms.shape.z, 0.0, 1.0);
        _377 = _360 * (_374 * _374);
        break;
    } while(false);
    out.out_var_SV_Target = float4(((((((_73 + _97) + _122) + _147) * 0.125) + ((((_175 + _200) + _226) + _251) * 0.03125)) + ((((_278 + _302) + _327) + _352) * 0.0625)) + (_377 * 0.125), 1.0);
    return out;
}

