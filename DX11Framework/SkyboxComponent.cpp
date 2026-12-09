#include "SkyboxComponent.h"
#include "GODX.h"
#include "CameraComponent.h"

ID3D11DepthStencilState* SkyboxComponent::s_skyboxDepthStencilState = nullptr;

SkyboxComponent::SkyboxComponent() : MeshComponent(new SkyboxMaterial())
{
    Settings settings = ENABLED | UPDATE | RENDER;
    m_settings = settings;
    LoadMesh("Models/3DSMax/cube.obj");
    m_material->LoadShadersAndInputLayout(L"SkyboxShader.hlsl");
    m_material->LoadTexture(GODX::GetDevice(), L"Textures\\SeaSkybox.dds", Diffuse);
    m_material->m_diffuse.w = 1.0f;
    m_material->m_cullType = FRONT;
}

bool SkyboxComponent::Render(ID3D11DeviceContext* DeviceContext, ID3D11Buffer* PerObjectBuffer, ID3D11Buffer* PerFrameBuffer, PerFrameData* FrameData, D3D11_MAPPED_SUBRESOURCE* Subresource, ID3D11BlendState* TransparentBlendState)
{
	if (s_skyboxDepthStencilState == nullptr)
	{
        HRESULT hr;
        D3D11_DEPTH_STENCIL_DESC skyboxDepthStencil = {};
        skyboxDepthStencil.DepthEnable = true;
        skyboxDepthStencil.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
        skyboxDepthStencil.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
        hr = GODX::GetDevice()->CreateDepthStencilState(&skyboxDepthStencil, &s_skyboxDepthStencilState);
        if (FAILED(hr)) return false;
	}

    DeviceContext->OMSetDepthStencilState(s_skyboxDepthStencilState, NULL);

    D3D11_MAPPED_SUBRESOURCE poSubresource;

    SetCullState(DeviceContext);


    bool unordered = SetTransparency(TransparentBlendState, DeviceContext);
    if (unordered) return true;

    Shader* shader = m_material->GetShader();
    DeviceContext->IASetInputLayout(shader->InputLayout);

    UINT stride = { sizeof(SimpleVertex) };
    UINT offset = 0;

    SetBuffersAndShaders(DeviceContext, shader);
    m_material->SetResources(DeviceContext);

    WriteToFrameBuffer(DeviceContext, PerFrameBuffer, Subresource, FrameData);
    WriteToObjectBuffer(DeviceContext, PerObjectBuffer, &poSubresource);


    //Draw the Mesh.
    DeviceContext->DrawIndexed(m_mesh->IndexCount, 0, 0);

    //DeviceContext->OMSetDepthStencilState(NULL, NULL);
    return false;
}

void SkyboxComponent::Update(const float& deltaTime)
{
    CameraComponent* cam = CameraComponent::GetCurrentCamera();
    if (cam) 
        GetTransform()->SetLocation(cam->GetTransform()->GetLocation());
}
