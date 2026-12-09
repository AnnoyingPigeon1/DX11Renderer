#pragma once
#include "MeshComponent.h"
#include "SkyboxMaterial.h"
class SkyboxComponent : public MeshComponent
{
private:
	static ID3D11DepthStencilState* s_skyboxDepthStencilState;
public:
	SkyboxComponent();

	virtual bool Render(ID3D11DeviceContext* DeviceContext, ID3D11Buffer* PerObjectBuffer, ID3D11Buffer* PerFrameBuffer,
		struct PerFrameData* FrameData, D3D11_MAPPED_SUBRESOURCE* Subresource, ID3D11BlendState* TransparentBlendState = nullptr) override;

	virtual void Update(const float& deltaTime) override;

	static void ClearStaticVariables() { if (s_skyboxDepthStencilState) s_skyboxDepthStencilState->Release(); }
};

