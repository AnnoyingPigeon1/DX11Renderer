#pragma once
#include <windows.h>
#include <d3d11_4.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <typeindex>
#include <unordered_map>

#include "Debug.h"
#include "Component.h"

using namespace DirectX;

struct Transform
{
	Transform()
	{
		Location =	XMFLOAT3(0.0f, 0.0f, 0.0f);
		Rotation =	XMFLOAT3(0.0f, 0.0f, 0.0f);
		Scale =		XMFLOAT3(1.0f, 1.0f, 1.0f);
	}
private:
	XMFLOAT3 Location;
	XMFLOAT3 Rotation;
	XMFLOAT3 Scale;

	XMFLOAT3 Forward = {};
	XMFLOAT3 Right = {};
	XMFLOAT3 Up = {};
public:

	void SetLocation(XMFLOAT3 Destination);
	void SetRotation(XMFLOAT3 Rotation);
	void SetScale(XMFLOAT3 Scale);
	void SetLocationFromVector(XMVECTOR Destination);
	void SetRotationFromVector(XMVECTOR Rotation);
	void SetScaleFromVector(XMVECTOR Scale);
	void SetTransform(const XMMATRIX& Transform);
	XMFLOAT3 GetLocation()		const { return Location; }
	XMFLOAT3 GetRotation()		const { return Rotation; }
	XMFLOAT3 GetScale()			const { return Scale; }
	XMVECTOR GetLocationVector()const { return XMLoadFloat3(&Location); }
	XMVECTOR GetRotationVector()const;
	XMVECTOR GetScaleVector()	const { return XMLoadFloat3(&Scale);	}

	XMVECTOR GetForwardVector() const;
	XMVECTOR GetRightVector() const;
	XMVECTOR GetUpVector() const;
	XMFLOAT3 GetForward() const;
	XMFLOAT3 GetRight() const;
	XMFLOAT3 GetUp() const;

	XMMATRIX GetTransform() const;
};

class SceneObject
{

public:
	SceneObject();
	~SceneObject();

	Transform m_transform = Transform();
	void Update(const float& deltaTime);
	bool Render(ID3D11DeviceContext* DeviceContext, ID3D11Buffer* PerObjectBuffer, ID3D11Buffer* PerFrameBuffer,
		struct PerFrameData* FrameData, D3D11_MAPPED_SUBRESOURCE* Subresource, ID3D11BlendState* TransparentBlendState = nullptr);

	inline void SetLocation(XMFLOAT3 Location) { m_transform.SetLocation(Location); }
	inline void SetRotation(XMFLOAT3 Rotation) { m_transform.SetRotation(Rotation); }
	inline void SetScale(XMFLOAT3 Scale) { m_transform.SetScale(Scale); }
	inline XMFLOAT3 GetLocation() const { return m_transform.GetLocation(); }
	inline XMFLOAT3 GetRotation() const { return m_transform.GetRotation(); }
	inline XMFLOAT3 GetScale() const { return m_transform.GetScale(); }

	template<typename T>
	T* AddComponent();
	template<typename T>
	void RemoveComponent();
	template<typename T>
	T* GetComponent();

private:
	std::unordered_map<std::type_index, Component*> m_components{};
};

template<typename T>
T* SceneObject::AddComponent()
{
	T* temp = new T();

	if (std::is_base_of<Component, T>().value != 1)
	{
		Debug::Log("Tried to add a non-component to SceneObject");
		return nullptr;
	}
	Component* comp = dynamic_cast<class Component*>(temp);

	comp->m_owner = this;

	std::pair<std::type_index, Component*> pair(typeid(T), comp);
	m_components.insert(pair);
	return temp;
}

template<typename T>
void SceneObject::RemoveComponent()
{
	auto index = m_components.find(typeid(T));
	if (index == m_components.end());
	m_components.erase(index); //Removes and destroys component.
}

template<typename T>
T* SceneObject::GetComponent()
{
	if (m_components.empty()) return nullptr;
	auto index = m_components.find(typeid(T));
	if (index == m_components.end()) return nullptr;
	if (index->second == nullptr)
	{
		m_components.erase(index);
		return nullptr;
	}

	return static_cast<T*>(index->second);
}
