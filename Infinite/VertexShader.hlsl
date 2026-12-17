// 변환 행렬(월드, 뷰, 투영)
// 프레임마다 동시에 업데이트
cbuffer ConstantBuffer : register(b0)
{
    float4x4 worldMatrix;           // 월드 변환행렬         -> 월드공간
    float4x4 viewMatrix;            // 뷰 변환행렬           -> 뷰공간
    float4x4 projectionMatrix;      // 원근 투영 변환행렬     -> 클립공간
                                    // VS -> Tessellation -> GS -> Raster에서 정점이 클립공간에 있음
                                    // VS 이전에 정점을 생성(GS) Topology 세분화(Tessellation)를 하지않고 w값이 서로 다른 클립공간으로 이동후 진행하는 이유는?
                                    // 실제 클립은 Rasterizer에서 컬링 이후에 일어난다.

    float4x4 transform;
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