#pragma once
#include <windows.h>
#include <d3d11_4.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>

using namespace DirectX;

struct Attenuation
{
	Attenuation(float Constant = 0.0f, float Linear = 0.2f, float Quadratic = 0.0f, float Range = 100.0f)
	{
		this->Constant = Constant;
		this->Linear = Linear;
		this->Quadratic = Quadratic;
		this->Range = Range;
	}

	float Constant;
	float Linear;
	float Quadratic;
	float Range = 100.0f;
};

struct PointLight
{
	Attenuation Attenuation;
	XMFLOAT4 Position = { 0.0f, 0.0f, 0.0f, 0.0f };
	XMFLOAT4 Ambient = { 0.0f, 0.0f, 0.0f, 0.0f };
	XMFLOAT4 Diffuse = { 0.2f, 0.2f, 0.2f, 0.0f };
};

