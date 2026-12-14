#pragma once

#include <DirectXMath.h>
using namespace DirectX;


//typedef struct
//{
//	float x;
//	float y;
//	float z;
//}XMVECTOR3;

XMFLOAT3 operator+(const XMFLOAT3& m, const XMFLOAT3& other)
{
	XMFLOAT3 result;
	result.x = m.x + other.x;
	result.y = m.y + other.y;
	result.z = m.z + other.z;

	return result;
}