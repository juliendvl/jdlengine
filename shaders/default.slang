// Must match core::Vertex: the locations follow the declaration order.
struct VertexInput
{
    float3 position : POSITION; // location 0
    float3 normal : NORMAL;     // location 1
    float2 uv : TEXCOORD0;      // location 2
};

struct VertexOutput
{
    float3 normal;
    float2 uv;
    float4 sv_position : SV_Position;
};

[shader("vertex")]
VertexOutput vert_main(VertexInput input)
{
    VertexOutput output;
    output.sv_position = float4(input.position, 1.0);
    output.normal = input.normal;
    output.uv = input.uv;
    return output;
}

[shader("fragment")]
float4 frag_main(VertexOutput in_vert) : SV_Target
{
    // No material yet: display the normal, remapped from [-1, 1] to [0, 1].
    float3 color = 0.5 * in_vert.normal + 0.5;
    return float4(color, 1.0);
}
