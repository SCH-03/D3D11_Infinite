#include "CameraClass.h"
#include "Math.h"



CameraClass::CameraClass()
{
	m_positionX = 0.0f;
	m_positionY = 0.0f;
	m_positionZ = 0.0f;

	m_rotationX = 0.0f;
	m_rotationY = 0.0f;
	m_rotationZ = 0.0f;
}


//CameraClass::CameraClass(const CameraClass& other)
//{
//
//}

CameraClass::~CameraClass()
{

}

void CameraClass::SetPosition(float x, float y, float z)
{
	m_positionX = x;
	m_positionY = y;
	m_positionZ = z;

	return;
}

void CameraClass::SetRotation(float x, float y, float z)
{
	m_rotationX = x;
	m_rotationY = y;
	m_rotationZ = z;

	return;
}

XMFLOAT3 CameraClass::GetPosition()
{
	return XMFLOAT3(m_positionX, m_positionY, m_positionZ);
}

XMFLOAT3 CameraClass::GetRotation()
{
	return XMFLOAT3(m_rotationX, m_rotationY, m_rotationZ);
}


// up 벡터, 위치, 회전 등 변수를 설정하여 원위치에서 +z를 바라보는 view변환행렬을 만듦
// position, LookAt, Up 값으로 D3DXMatrixLookAtLH() 함수를 호출하여 카메라 회전과 변환을 표현하는 뷰행렬을 만들수 있다.
void CameraClass::Render()
{
	XMFLOAT3 up, position, lookAt;
	float yaw, pitch, roll;
	XMMATRIX rotationMatrix;

	// up 벡터
	// y-up 
	up.x = 0.0f;
	up.y = 1.0f;
	up.z = 0.0f;

	// 월드 좌표에서 카메라 위치를 설정
	position.x = m_positionX;
	position.y = m_positionY;
	position.z = m_positionZ;

	// 카메라가 보는 방향
	lookAt.x = 0.0f;
	lookAt.y = 0.0f;
	lookAt.z = 1.0f;

	// yaw(Y축), pitch(X축), roll(Z축) 회전값을 라디안 값으로 설정
	pitch = m_rotationX * 0.0174532925f;
	yaw = m_rotationY * 0.0174532925f;
	roll = m_rotationZ * 0.0174532925f;

	// 회전 행렬 생성
	// 라디안 값으로 회전 행렬 만들기.
	// D3DXMatrixRotationYawPitchRoll - D3D9 10 버전
	/*
	XMMATRIX XM_CALLCONV XMMatrixRotationRollPitchYaw(
		[in] float Pitch,	라디안
		[in] float Yaw,		라디안
		[in] float Roll		라디안
	) noexcept;
	*/
	// 각 축에 대한 회전행렬을 구하는 함수는 
	/*
	XMMatrixRotationX()
	XMMatrixRotationY()
	XMMatrixRotationZ()

	XMMATRIX XM_CALLCONV XMMatrixRotationX(
		[in] float Angle	라디안
	) noexcept;
	*/

	rotationMatrix = XMMatrixRotationRollPitchYaw(pitch, yaw, roll);



	// lookAt, up 벡터를 회전행렬로 회전 변환
	/*
	XMVECTOR XM_CALLCONV XMVector3TransformCoord(
		[in] FXMVECTOR V,	3D 벡터
		[in] FXMMATRIX M	변환 매트릭스
	) noexcept;
	반환 : 변환된 벡터
	*/
	/*
	XMFLOAT3를 XMVECTOR로
	XMVECTOR XM_CALLCONV XMLoadFloat3(
		[in] const XMFLOAT3 * pSource 
	) noexcept;
	반환 : XMVECTOR

	XMVECTOR를 XMFLOAT3로
	void XM_CALLCONV XMStoreFloat3(
		[out] XMFLOAT3  *pDestination,	데이터를 저장할 포인터
		[in]  FXMVECTOR V				XMFLOAT3화 시킬 XMVECTOR
	) noexcept;
	반환 : XMFLOAT3
	*/
	
	// XMFLOAT3 -> XMVECTOR로
	XMVECTOR v_lookAt = XMLoadFloat3(&lookAt);
	XMVECTOR v_up = XMLoadFloat3(&up);
	XMVECTOR v_position = XMLoadFloat3(&position);

	// XMVECTOR로 rotationMatrix로 회전
	XMVector3TransformCoord(v_lookAt, rotationMatrix);
	XMVector3TransformCoord(v_up, rotationMatrix);

	// 회전된 XMVECTOR -> XMFLOAT3로
	XMStoreFloat3(&lookAt, v_lookAt);

	// 회전된 방향을 바라보는  lookAt을 position으로 이동
	lookAt = position + lookAt;

	// 회전 및 이동이 적용된 lookAt을 다시 XMVECTOR로
	v_lookAt = XMLoadFloat3(&lookAt);

	// 뷰 행렬 생성
	/*
	XMMATRIX XM_CALLCONV XMMatrixLookAtLH(
		[in] FXMVECTOR EyePosition,			카메라의 위치
		[in] FXMVECTOR FocusPosition,		초점 위치
		[in] FXMVECTOR UpDirection			카메라의 위쪽 방향
	) noexcept;
	반환 : 월드공간에서 뷰 공간으로 변환하는 뷰 행렬
	*/

	m_viewMatrix = XMMatrixLookAtLH(v_position, v_lookAt, v_up);

	return;
}




void CameraClass::GetViewMatrix(XMMATRIX& viewMatrix)
{
	viewMatrix = m_viewMatrix;

	return;
}



