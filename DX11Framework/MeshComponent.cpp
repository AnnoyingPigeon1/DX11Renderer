#include "MeshComponent.h"
#include "SimpleVertex.h"
#include "GODX.h"

std::unordered_map<size_t, MeshData> MeshComponent::s_Meshes = std::unordered_map<size_t, MeshData>();

bool MeshComponent::Render(ID3D11DeviceContext* DeviceContext, ID3D11Buffer* PerObjectBuffer, ID3D11Buffer* PerFrameBuffer,
    struct PerFrameData* FrameData, D3D11_MAPPED_SUBRESOURCE* Subresource, ID3D11BlendState* TransparentBlendState)
{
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
    return false;
}

/// <summary>
/// Sets Cull state based on Global Wireframe or PerObject Cull State.
/// </summary>
/// <param name="DeviceContext"></param>
void MeshComponent::SetCullState(ID3D11DeviceContext* DeviceContext)
{
    if (GODX::s_WireFrameEnabled)
    {
        DeviceContext->RSSetState(GODX::GetWireframe());
    }
    else
    {
        switch (m_material->m_cullType)
        {
        case(BACK):
            DeviceContext->RSSetState(GODX::GetCullBackFace());
            break;
        case(FRONT):
            DeviceContext->RSSetState(GODX::GetCullFrontFace());
            break;
        case(NONE):
            DeviceContext->RSSetState(GODX::GetNoCull());
            break;
        default:
            DeviceContext->RSSetState(GODX::GetCullBackFace());
            break;
        }
    }
}

/// <summary>
/// Sets the transparency of the Object.
/// </summary>
/// <param name="TransparentBlendState"></param>
/// <param name="DeviceContext"></param>
/// <param name="retFlag"></param>
/// <returns></returns>
bool MeshComponent::SetTransparency(ID3D11BlendState* TransparentBlendState, ID3D11DeviceContext* DeviceContext)
{
    if (m_material->m_diffuse.w < 0.9f)
    {
        if (TransparentBlendState == nullptr) return true; //If the blend state is not set, we can assume this object hasn't been distance sorted yet.
        else
        {
            const float blend[]{ 1.0f, 1.0f, 1.0f, 1.0f };
            DeviceContext->OMSetBlendState(TransparentBlendState, blend, 0xffffffff); //If the transparent blend state is set, render this object.
        }
    }
    else DeviceContext->OMSetBlendState(NULL, NULL, 0xffffffff); //Disable Transparency.
    return false;
}

void MeshComponent::WriteToObjectBuffer(ID3D11DeviceContext* DeviceContext, ID3D11Buffer* PerObjectBuffer, D3D11_MAPPED_SUBRESOURCE* poSubresource)
{
    ZeroMemory(poSubresource, sizeof(D3D11_MAPPED_SUBRESOURCE));
    DeviceContext->Map(PerObjectBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, poSubresource);
    memcpy(poSubresource->pData, m_material->PopulateBuffer(), sizeof(MaterialData));
    DeviceContext->Unmap(PerObjectBuffer, 0);

    //DeviceContext->VSSetConstantBuffers(1, 1, &PerObjectBuffer);
    //DeviceContext->PSSetConstantBuffers(1, 1, &PerObjectBuffer);
}

void MeshComponent::WriteToFrameBuffer(ID3D11DeviceContext* DeviceContext, ID3D11Buffer* PerFrameBuffer, D3D11_MAPPED_SUBRESOURCE* Subresource, PerFrameData* FrameData)
{
    ZeroMemory(Subresource, sizeof(D3D11_MAPPED_SUBRESOURCE));
    DeviceContext->Map(PerFrameBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, Subresource);
    FrameData->World = XMMatrixTranspose(m_owner->m_transform.GetTransform());
    memcpy(Subresource->pData, FrameData, sizeof(PerFrameData));
    DeviceContext->Unmap(PerFrameBuffer, 0);

    //const ID3D11Resource* buffer; 
    //DeviceContext->VSSetConstantBuffers(0, 1, &PerFrameBuffer);
    //DeviceContext->PSSetConstantBuffers(0, 1, &PerFrameBuffer);
}

void MeshComponent::LoadMesh(const char* FilePath, bool InvertTexCoords)
{
    size_t hash = std::hash<const char*>()._Do_hash(FilePath);

    auto index = s_Meshes.find(hash);
    if (index != s_Meshes.end())
    {
        m_meshKey = hash;
        m_mesh = &s_Meshes[hash];
        return;
    }
    MeshData mesh = OBJLoader::Load(FilePath, GODX::GetDevice(), InvertTexCoords);
    s_Meshes[hash] = mesh;
    m_mesh = &s_Meshes[hash];
    m_meshKey = hash;
}

/// <summary>
/// Sets the vertex and index buffers and shaders.
/// </summary>
void MeshComponent::SetBuffersAndShaders(ID3D11DeviceContext* DeviceContext, Shader* Shader)
{
    //Set Vertex and Index Buffers.
    DeviceContext->IASetVertexBuffers(0, 1, &m_mesh->VertexBuffer, &m_mesh->VBStride, &m_mesh->VBOffset);
    DeviceContext->IASetIndexBuffer(m_mesh->IndexBuffer, DXGI_FORMAT_R16_UINT, 0);
    DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    DeviceContext->VSSetShader(Shader->VertexShader, nullptr, 0); //Set Vertex Shader.
    DeviceContext->PSSetShader(Shader->PixelShader, nullptr, 0); //Set Pixel Shader.
}
