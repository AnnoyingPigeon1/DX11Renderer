#include "SkyboxMaterial.h"

void SkyboxMaterial::SetResources(ID3D11DeviceContext* DeviceContext)
{
	auto diff = GetTexture(Diffuse);
	if (diff != nullptr) DeviceContext->PSSetShaderResources(m_skyboxSlot, 1, &diff);
}
