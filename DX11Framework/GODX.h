#pragma once

#include <windows.h>
#include <d3d11_4.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <chrono>

#include "SceneObject.h"
#include "SimpleVertex.h"
#include "OBJLoader.h"
#include "Material.h"
#include "Light.h"



using namespace DirectX;

struct PerFrameData
{
	XMMATRIX Projection = {};
	XMMATRIX View = {};
	XMMATRIX World = {};
    XMFLOAT4 CameraPosition = XMFLOAT4(0.0f, 0.0f, -6.0f, 1.0f);
    PointLight Lights[8];
	
	XMFLOAT4 DiffuseLight = XMFLOAT4(0.8f, 1.0f, 1.0f, 1.0f);
	XMFLOAT4 SpecularLight = XMFLOAT4(0.8f, 0.8f, 0.8f, 1.0f);
	XMFLOAT4 AmbientLight = XMFLOAT4(0.0f, 0.05f, 0.02f, 1.0f);
	
	XMFLOAT4 DirectionalLight = XMFLOAT4(0.0f, -0.9f, 1.0f, 0.0f);
};

class GODX
{
	static ID3D11Device* s_Device;
	static D3D11_VIEWPORT s_Viewport;
	static ID3D11DeviceContext* s_DeviceContext;
	static PerFrameData s_FrameData;
	std::vector<SceneObject*> m_objects;
	
	static ID3D11RasterizerState* s_BackFaceCull;
	static ID3D11RasterizerState* s_FrontFaceCull;
	static ID3D11RasterizerState* s_NoCull;
	static ID3D11RasterizerState* s_Wireframe;

public:
	static bool s_WireFrameEnabled;

private:
	int m_WindowWidth = 1080;
	int _WindowHeight = 720;

	ID3D11SamplerState* m_bilinearSamplerState;
	IDXGIDevice* m_dxgiDevice = nullptr;
	IDXGIFactory2* m_dxgiFactory = nullptr;
	ID3D11RenderTargetView* m_frameBufferView = nullptr;
	IDXGISwapChain1* m_swapChain;


	ID3D11Buffer* mc_pfBuffer;
	ID3D11Buffer* mc_poBuffer;

	HWND m_windowHandle;

	XMFLOAT4X4 m_Origin;

	XMFLOAT4X4 m_View;
	XMFLOAT4X4 m_Projection;

	//Depth Buffers
	ID3D11Texture2D* m_depthStencilBuffer = nullptr;
	ID3D11Texture2D* m_skyboxDepthStencilBuffer = nullptr;
	ID3D11DepthStencilView* m_depthStencilView = nullptr;

	ID3D11BlendState* m_blendState;

	XMFLOAT4 m_diffuseLight;
	XMFLOAT4 m_diffuseMaterial;
	XMFLOAT4 m_ambientLight;
	XMFLOAT4 m_ambientMaterial;
	XMFLOAT3 m_lightDir;
	ID3D11ShaderResourceView* m_defaultTexture = nullptr;

	std::chrono::steady_clock::time_point previousTime;

public:
	HRESULT Initialise(HINSTANCE hInstance, int nCmdShow);
	HRESULT CreateWindowHandle(HINSTANCE hInstance, int nCmdShow);
	HRESULT CreateD3DDevice();
	HRESULT CreateSwapChainAndFrameBuffer();
	HRESULT InitPipelineVariables();
	HRESULT InitRunTimeData();
	~GODX();
	
	void LoadFromFile(LPCWSTR FilePath = L"Scene.json");

	void UpdateObjects();
	void DrawObjects();
	
	static ID3D11Device* GetDevice() { return s_Device; }
	static ID3D11DeviceContext* GetDeviceContext() { return s_DeviceContext; }
	static PerFrameData* GetFrameBuffer() {return &s_FrameData;}
	static const D3D11_VIEWPORT* GetViewport() {return &s_Viewport;}
	static ID3D11RasterizerState* GetCullBackFace() { return s_BackFaceCull; }
	static ID3D11RasterizerState* GetCullFrontFace() { return s_FrontFaceCull; }
	static ID3D11RasterizerState* GetNoCull() { return s_NoCull; }
	static ID3D11RasterizerState* GetWireframe() { return s_Wireframe; }
};