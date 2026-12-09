#pragma once
#include <windows.h>
#include <d3d11_4.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>

#define UPDATE 0b00000001
#define FIXEDUPDATE 0b00000010
#define RENDER 0b000000100;
#define ENABLED 0b00001000
typedef unsigned int Settings;

using namespace DirectX;
class Component
{
	friend class SceneObject;
protected:
	class SceneObject* m_owner = nullptr;
	Settings m_settings = ENABLED;


public:
	Component(Settings Settings = ENABLED)
	{
		m_settings = Settings;
	}
	~Component()
	{
		m_settings = 0;
		m_owner = nullptr;
	}

	bool ShouldUpdate() { return m_settings & UPDATE;}
	bool ShouldFixedUpdate() { return m_settings & FIXEDUPDATE;}
	bool ShouldRender() { return m_settings & RENDER;}
	bool IsEnabled() { return m_settings & ENABLED;}

	SceneObject* GetOwner() const { return m_owner; }
	struct Transform* GetTransform();

public:
	virtual void Update(const float& deltaTime) {};
	virtual void FixedUpdate() {};
	virtual bool Render(ID3D11DeviceContext* DeviceContext, ID3D11Buffer* PerObjectBuffer, ID3D11Buffer* PerFrameBuffer,
		struct PerFrameData* FrameData, D3D11_MAPPED_SUBRESOURCE* Subresource, ID3D11BlendState* TransparentBlendState = nullptr) {return false;};
};

