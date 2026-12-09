#pragma once
#include "Material.h"
class SkyboxMaterial : public Material
{
protected:
#define m_skyboxTexture m_diffuseTex;
	UINT m_skyboxSlot = 4;
public:
	virtual void SetResources(ID3D11DeviceContext* DeviceContext) override;
};

