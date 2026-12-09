#include "CameraComponent.h"
#include "GODX.h"

std::vector<CameraComponent*> CameraComponent::s_Cameras = std::vector<CameraComponent*>();
CameraComponent* CameraComponent::s_Current = nullptr;

void CameraComponent::UpdateCameraInfo()
{
	const D3D11_VIEWPORT* viewport = GODX::GetViewport();
	float aspect = viewport->Width / viewport->Height;

	XMMATRIX perspective =XMMatrixIdentity() * XMMatrixPerspectiveFovLH(XMConvertToRadians(m_fov), aspect, m_nearClippingPlane, m_farClippingPlane);
	PerFrameData* FrameData = GODX::GetFrameBuffer();
	
	XMFLOAT3 location = m_owner->m_transform.GetLocation();
	
	FrameData->Projection = XMMatrixTranspose(perspective);
	FrameData->CameraPosition = XMFLOAT4(location.x, location.y, location.z, 1.0f);

	XMFLOAT3 up{ 0.0f, 1.0f, 0.0f };
	if (m_cameraType == LOOKAT)
	{
		FrameData->View = XMMatrixTranspose(XMMatrixLookAtLH(XMLoadFloat3(&location),
			XMLoadFloat3(&m_viewTarget),
			XMLoadFloat3(&up)));

	}
	else if (m_cameraType == FREE)
	{
		FrameData->View = XMMatrixTranspose(XMMatrixLookToLH(m_owner->m_transform.GetLocationVector(), m_owner->m_transform.GetForwardVector(), m_owner->m_transform.GetUpVector()));
	}
}
