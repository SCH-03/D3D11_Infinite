#pragma once

// 뷰 포인트
// 전처리문 #define, #if, #ifdef, #ifndef, #defined, #undef 
// 컴파일 이전에 미리 처리되는 문장
// 기존에 있는 방대한 코드를 지우지 않고 활성화/비활성화 하는데 가장 많이 사용된다.
// 파일 처리 : #include
// 형태 정의 : #define, #undef
// 조건 처리 : #if, #ifdef, #ifndef, #else, #elif, #endif
// 에러 처리 : #error
// 디버깅	: #line
// 컴파일 옵션 처리 : #pragma
// 
//
// 
//#if : ~이 참이라면
//#ifdef : ~이 정의되어 있다면
//#else : #if나 #ifdef에 대응
//#elif : "else if"
//#endif : #if, #ifdef, #infdef가 끝났음을 알린다.

// #ifndef 헤더명_H__~ #endif
// 헤더파일이 겹치는 것을 막기 위한 일종의 매크로
#ifndef _CAMERACLASS_H_
#define _CAMERACLASS_H_

#include <DirectXMath.h>

using namespace DirectX;

class CameraClass
{
public:
	CameraClass();
	//CameraClass(const CameraClass&); 다른 CameraClass를 덮어쓰는경우 현재는 필요없어보여 주석처리
	~CameraClass();

	void SetPosition(float x, float y, float z);		// 카메라 위치 설정
	void SetRotation(float x, float y, float z);		// 카메라 회전 설정

	XMFLOAT3 GetPosition();
	XMFLOAT3 GetRotation();	
			
	void Render();	// 카메라의 위치와 회전값을 사용하여 뷰행렬을 만들고 업데이트 
	void GetViewMatrix(XMMATRIX& viewMatrix);

private:
	float m_positionX, m_positionY, m_positionZ;
	float m_rotationX, m_rotationY, m_rotationZ;
	XMMATRIX m_viewMatrix;

};


#endif
