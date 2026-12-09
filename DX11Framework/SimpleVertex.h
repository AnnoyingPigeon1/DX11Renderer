#pragma once
#include <Windows.h>
#include <d3d11_4.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
struct SimpleVertex
{
	DirectX::XMFLOAT3 Position;
	DirectX::XMFLOAT3 Normal;
	DirectX::XMFLOAT2 UV;
	//DirectX::XMFLOAT3 Tangent;
	
	bool operator<(const SimpleVertex other) const;
};

