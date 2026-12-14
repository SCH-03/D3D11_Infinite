// VS에서 보내준 구조체 데이터를 그대로 받을 수 있게 같은 구조체 정의
// 이름이 달라져도 되지만 이해하기 쉽게 동일한 이름으로 정의
struct PSInput
{
    float4 position : SV_Position;
    float4 color : COLOR;
};


float4 PSmain(PSInput input) : SV_TARGET
{
    // VS에서 받은 색상을 기반으로 래스터라이져에 의해 보간된 색상을 그대로 출력
    return input.color;
}