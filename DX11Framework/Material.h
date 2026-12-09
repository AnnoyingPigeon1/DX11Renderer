#pragma once
#include <windows.h>
#include <d3d11_4.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <unordered_map>
#include <string>
#include "Debug.h"

using namespace DirectX;

enum TextureType
{
	None,
	Diffuse, 
	Specular,
	Normal
};

enum CullType
{
	BACK,
	FRONT,
	NONE
};

struct MaterialData
{
	//friend class GODX;

	XMFLOAT4 DiffuseMaterial;
	XMFLOAT4 SpecularMaterial;
	XMFLOAT4 AmbientMaterial;

	float SpecularIntensity;
	UINT HasDiffuseTexture;
	UINT HasSpecularTexture;
	UINT HasNormalTexture;
};

struct Shader
{
	ID3D11VertexShader* VertexShader = nullptr;
	ID3D11PixelShader* PixelShader = nullptr;
	ID3D11InputLayout* InputLayout = nullptr;

	//Should be written to during drawing.
	MaterialData Data;
};

class Material
{
private:
	static std::unordered_map<size_t, Shader*> s_Shaders;

private:
	UINT m_diffuseSlot = 0;
	UINT m_specularSlot = 1;
	UINT m_normalSlot = 2;


protected:
	//Key to the shared shaders map.
	size_t m_shaderKey = 0;
	LPCWSTR m_shaderPath = L"SimpleShaders.hlsl";
	
	ID3D11ShaderResourceView* m_diffuseTex = nullptr;
	ID3D11ShaderResourceView* m_specularTex = nullptr;
	ID3D11ShaderResourceView* m_normalTex = nullptr;

	//The shader this material is using. If nullptr, use GetShader or LoadShadersAndInputLayout.
	Shader* m_shader = nullptr;

public:
	Material() = default;

	XMFLOAT4 m_diffuse	=	{ 0.5f, 0.5f, 0.5f, 1.0f };
	XMFLOAT4 m_specular =	{ 0.4f, 0.4f, 0.4f, 155.0f };
	XMFLOAT4 m_ambient	=	{ 0.1f, 0.1f, 0.1f, 1.0f };

	virtual bool LoadShadersAndInputLayout(const LPCWSTR ShaderPath = L"SimpleShaders.hlsl", const LPCWSTR EntryPoint = L"VS_main");
	virtual bool LoadTexture(ID3D11Device* Device, const wchar_t* FilePath, TextureType Type);
	bool HasTexture(TextureType Type);

	ID3D11ShaderResourceView* GetTexture(TextureType Type) const;
	Shader* GetShader();

	virtual void SetResources(ID3D11DeviceContext* DeviceContext);

	MaterialData* PopulateBuffer();

	CullType m_cullType = BACK;
};

