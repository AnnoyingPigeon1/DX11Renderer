#include "SceneObject.h"

SceneObject::SceneObject()
{
	m_components = std::unordered_map<std::type_index, Component*>();
	m_transform = Transform();
}

SceneObject::~SceneObject()
{
	for (auto component : m_components)
	{
		if (component.second != nullptr)
		{
			delete component.second;
		}
	}

	m_components.clear();
}

void SceneObject::Update(const float& deltaTime)
{
	for (std::pair<std::type_index, Component*> element: m_components)
	{
		Component* comp = element.second;
		if (comp == nullptr)
		{
			Debug::Log("Can't update as component was a nullptr!");
			continue;
		}

		if (comp->IsEnabled())
		{
			if(comp->ShouldUpdate()) comp->Update(deltaTime);
		}
	}
}

/// <summary>
/// Renders the object.
/// </summary>
/// <returns>True if the object is transparent. If the object is transparent it won't be renderered.</returns>
bool SceneObject::Render(ID3D11DeviceContext* DeviceContext, ID3D11Buffer* PerObjectBuffer, ID3D11Buffer* PerFrameBuffer,
	struct PerFrameData* FrameData, D3D11_MAPPED_SUBRESOURCE* Subresource, ID3D11BlendState* TransparentBlendState)
{
	for (std::pair<std::type_index, Component*> element : m_components)
	{
		Component* comp = element.second;
		if (comp == nullptr)
		{
			Debug::Log("Can't draw as component was a nullptr!");
			continue;
		}

		if (comp->IsEnabled())
		{
			if (comp->ShouldRender())
			{
				return comp->Render(DeviceContext, PerObjectBuffer, PerFrameBuffer, FrameData, Subresource, TransparentBlendState);
			}
		}
	}

	return false;
}

void Transform::SetLocation(XMFLOAT3 Destination)
{
	Location = Destination;
}

void Transform::SetRotation(XMFLOAT3 Rotation)
{
	this->Rotation = Rotation;


	XMMATRIX rotationMatrix = XMMatrixIdentity() * XMMatrixRotationRollPitchYawFromVector(GetRotationVector());
	XMFLOAT3 worldForward{ 0.0f, 0.0f, 1.0f };
	XMFLOAT3 worldRight{ 1.0f, 0.0f, 0.0f };

	XMStoreFloat3(&Right, XMVector3TransformCoord(XMLoadFloat3(&worldRight), rotationMatrix));
	XMStoreFloat3(&Forward, XMVector3TransformCoord(XMLoadFloat3(&worldForward), rotationMatrix));
	XMStoreFloat3(&Up, XMVector3Cross(XMLoadFloat3(&Forward), XMLoadFloat3(&Right)));
}

void Transform::SetScale(XMFLOAT3 Scale)
{
	this->Scale = Scale;
}

void Transform::SetLocationFromVector(XMVECTOR Destination)
{
	XMStoreFloat3(&Location, Destination);
}

void Transform::SetRotationFromVector(XMVECTOR Rotation)
{
	XMStoreFloat3(&this->Rotation, Rotation);
}

void Transform::SetScaleFromVector(XMVECTOR Scale)
{
	XMStoreFloat3(&this->Scale, Scale);
}

void Transform::SetTransform(const XMMATRIX& Transform)
{
	XMVECTOR OutScale, OutRot, OutLoc;

	XMMatrixDecompose(&OutScale, &OutRot, &OutLoc, Transform);
	XMStoreFloat3(&Location, OutLoc);
	XMStoreFloat3(&Rotation, OutRot);
	XMStoreFloat3(&Scale, OutScale);
}

XMVECTOR Transform::GetRotationVector() const 
{	
	XMFLOAT3 temp;
	temp.x = XMConvertToRadians(Rotation.x);
	temp.y = XMConvertToRadians(Rotation.y);
	temp.z = XMConvertToRadians(Rotation.z);
	return XMLoadFloat3(&temp); 
}

XMVECTOR Transform::GetForwardVector() const
{
	XMFLOAT3 WorldForward = XMFLOAT3(0.0f, 0.0f, 1.0f);
	return XMVector3TransformCoord(XMLoadFloat3(&WorldForward), XMMatrixRotationRollPitchYawFromVector(GetRotationVector()));
}

XMVECTOR Transform::GetRightVector() const
{
	XMFLOAT3 WorldRight = XMFLOAT3(1.0f, 0.0f, 0.0f);
	return XMVector3TransformCoord(XMLoadFloat3(&WorldRight), XMMatrixRotationRollPitchYawFromVector(GetRotationVector()));
}

XMVECTOR Transform::GetUpVector() const
{
	XMFLOAT3 WorldUp = XMFLOAT3(0.0f, 1.0f, 0.0f);
	return XMVector3TransformCoord(XMLoadFloat3(&WorldUp), XMMatrixRotationRollPitchYawFromVector(GetRotationVector()));
}

XMFLOAT3 Transform::GetRight() const
{
	XMFLOAT3 right;
	XMStoreFloat3(&right, GetRightVector());
	return right;
}

XMFLOAT3 Transform::GetUp() const
{
	XMFLOAT3 up;
	XMStoreFloat3(&up, GetUpVector());
	return up;
}

XMFLOAT3 Transform::GetForward() const
{
	XMFLOAT3 forward;
	XMStoreFloat3(&forward, GetForwardVector());
	return forward;
}





XMMATRIX Transform::GetTransform() const
{
	return	XMMatrixIdentity()
		* XMMatrixScalingFromVector(GetScaleVector())
		* XMMatrixRotationRollPitchYawFromVector(GetRotationVector())
		* XMMatrixTranslationFromVector(GetLocationVector());
}
