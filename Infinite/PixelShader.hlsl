cbuffer ConstantBuffer : register(b0)
{
    float4x4 worldMatrix;
    float4x4 viewMatrix;
    float4x4 projectionMatrix;
    
    float4x4 transform;
    //float4x4 scale;
}

struct PSInput
{
    float4 pos : SV_POSITION;
    float4 color : COLOR;
};

float4 PSmain(PSInput input) : SV_TARGET
{
    
    //return mul(float4(pos.x, pos.y, pos.z, 1.0f), transform);
    
    return input.color;
}