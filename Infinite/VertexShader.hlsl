// 변환 행렬(월드, 뷰, 투영)
// 프레임마다 동시에 업데이트
cbuffer MatrixBuffer
{
    matrix worldMatrix;
    matrix viewMatrix;
    matrix projectionMatrix;
};


struct VSInput
{
    float4 position : POSITIONT;
    float4 color : COLOR;
};

struct PSInput
{
    float4 position : SV_POSITION;
    float4 color : COLOR;
};


PSInput VSmain(VSInput input)
{
    // 픽셀 셰이더의 Input으로 들어갈 구조체 생성
    PSInput output;
    
    // 월드 -> 뷰 -> 투영 변환을 거쳐 래스터라이져로 들어가기 전에 클립이전의 클립공간으로 정점을 보냄. 
    output.position = mul(input.position, worldMatrix);
    output.position = mul(input.position, viewMatrix);
    output.position = mul(input.position, projectionMatrix);
    
    // 들어온 색상을 그대로 넘김.
    output.color = input.color;
    
    return output;
}