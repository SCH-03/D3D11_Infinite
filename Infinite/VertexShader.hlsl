cbuffer ConstantBuffer : register(b0)
{
    float4x4 worldMatrix;
    float4x4 viewMatrix;
    float4x4 projectionMatrix;
    
    float4x4 transform;
    //float4x4 scale;
}

struct VSInput
{
    float3 pos : POSITION;
    float4 color : COLOR;
};

struct VSOutput
{
    float4 pos : SV_POSITION;
    float4 color : COLOR;
};

VSOutput VSmain(VSInput input)
{
    VSOutput output;
    //pos.x = pos.x + 1.0f;
    //pos = mul(pos, scale);
    float4 pos = float4(input.pos, 1.0f);
    
    pos = mul(pos, transform);
    
    pos = mul(pos, worldMatrix);
    pos = mul(pos, viewMatrix);
    pos = mul(pos, projectionMatrix);
    
    output.pos = pos;
    output.color = input.color;

	return output;
}