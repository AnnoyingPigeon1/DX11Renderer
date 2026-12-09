#include "Material.h"
#include "DDSTextureLoader.h"
#include "GODX.h"

std::unordered_map<size_t, Shader*> Material::s_Shaders = std::unordered_map<size_t, Shader*>();


/// <summary>
/// Initializes Shaders and Input Layout for this Material.
/// </summary>
/// <param name="ShaderPath">The path to the HLSL Shader.</param>
/// <param name="EntryPoint">Where the Shader begins from.</param>
/// <returns>True if the shader was successfully loaded or already exists.</returns>
bool Material::LoadShadersAndInputLayout(const LPCWSTR ShaderPath, const LPCWSTR EntryPoint)
{
    //Check if the Shader is already loaded.
    size_t hash = std::hash<LPCWSTR>()._Do_hash(ShaderPath);

    auto index = s_Shaders.find(hash);
    if (index != s_Shaders.end())
    {
        m_shaderKey = hash;
        m_shader = s_Shaders[hash];
        return true;
    }

    //Load the shader.
    HRESULT hr = S_OK;
    ID3DBlob* errorBlob;
    ID3D11Device* device = GODX::GetDevice();

    Shader* shader = new Shader();

    DWORD dwShaderFlags = D3DCOMPILE_ENABLE_STRICTNESS;
#ifdef _DEBUG
    // Set the D3DCOMPILE_DEBUG flag and D3DCOMPILE_SKIP_OPTIMIZATION
    // This means the shader runs slower, but debugging is easier
    // As optimizations will move/remove lines of code in the shader
    // https://learn.microsoft.com/en-us/windows/win32/direct3dhlsl/d3dcompile-constants
    dwShaderFlags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#endif

    //Load Vertex Shader.
    ID3DBlob* vsBlob;
    hr = D3DCompileFromFile(ShaderPath, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, "VS_main", "vs_5_0", dwShaderFlags, 0, &vsBlob, &errorBlob);
    if (FAILED(hr))
    {
        const char* errorMsg = (const char*)errorBlob->GetBufferPointer();
        MessageBoxA(nullptr, errorMsg,NULL, MB_RETRYCANCEL);

        Debug::Log((char*)errorBlob->GetBufferPointer(), Debug::Error);
        errorBlob->Release();
        return false;
    }
    hr = device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &shader->VertexShader);
    if (FAILED(hr)) return false;


    //Initialize Input Layout.
    D3D11_INPUT_ELEMENT_DESC inputElementDesc[] =
    {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA,   0 },
        { "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    hr = device->CreateInputLayout(inputElementDesc, ARRAYSIZE(inputElementDesc), vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), &shader->InputLayout);
    if (FAILED(hr)) return false;

    //Load Pixel Shader.
    ID3DBlob* psBlob;
    hr = D3DCompileFromFile(ShaderPath, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, "PS_main", "ps_5_0", dwShaderFlags, 0, &psBlob, &errorBlob);
    if (FAILED(hr))
    {
        Debug::Log((char*)errorBlob->GetBufferPointer(), Debug::Error);
        errorBlob->Release();
        return false;
    }
    hr = device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &shader->PixelShader);


    //Release Blobs and Add Shader to Shader Map.
    vsBlob->Release();
    psBlob->Release();

    s_Shaders[hash] = shader;
    m_shader = s_Shaders[hash];
    m_shaderKey = hash;

    return true;
}

/// <summary>
/// Loads Texture from a supplied File.
/// </summary>
/// <param name="Device">The device being used. Defaults to default device if nullptr.</param>
/// <param name="FilePath">Path to the Texture file.</param>
/// <param name="TextureType">Which Texture this should write to.</param>
/// <returns>True if the texture is successfully loaded.</returns>
bool Material::LoadTexture(ID3D11Device* Device, const wchar_t* FilePath, TextureType Type)
{
	HRESULT hr;

	switch (Type)
	{
	default:
		return false;
	case Diffuse:
        hr = CreateDDSTextureFromFile(Device, FilePath, nullptr, &m_diffuseTex);
		break;
	case Specular:
        hr = CreateDDSTextureFromFile(Device, FilePath, nullptr, &m_specularTex);
		break;
	case Normal:
        hr = CreateDDSTextureFromFile(Device, FilePath, nullptr, &m_normalTex);
		break;
	}

	if (FAILED(hr)){return false;}
	else return true;
}

inline bool Material::HasTexture(TextureType Type)
{
    switch (Type)
    {
    case(Diffuse):
        return m_diffuseTex != nullptr;
    case(Specular):
        return m_specularTex != nullptr;
    case(Normal):
        return m_normalTex != nullptr;
    default:
        return false;
    }
}

/// <returns>Requested Texture.</returns>
ID3D11ShaderResourceView* Material::GetTexture(TextureType Type) const
{
    switch (Type)
    {
    case(Diffuse):
        return m_diffuseTex;
    case(Specular):
        return m_specularTex;
    case(Normal):
        return m_normalTex;
    }
	return nullptr;
}

Shader* Material::GetShader()
{
    auto index = s_Shaders.find(m_shaderKey);
    if (index == s_Shaders.end())
    {
        return nullptr;
    }

    return s_Shaders[m_shaderKey];
}

/// <summary>
/// Sets resources for the shader. Typically textures.
/// </summary>
void Material::SetResources(ID3D11DeviceContext* DeviceContext)
{
    auto diff = GetTexture(Diffuse);
    auto spec = GetTexture(Specular);
    auto norm = GetTexture(Normal);
    if (diff!= nullptr)DeviceContext->PSSetShaderResources(m_diffuseSlot, 1, &diff);
    if (spec != nullptr)DeviceContext->PSSetShaderResources(m_specularSlot, 1, &spec);
    if (norm != nullptr)DeviceContext->PSSetShaderResources(m_normalSlot, 1, &norm);
}
    
/// <summary>
/// Updates the shader data with material data.
/// </summary>
MaterialData* Material::PopulateBuffer()
{
    if (m_shader == nullptr)
    {
        if (m_shaderKey == std::hash<LPCWSTR>()._Do_hash(L"SimpleShaders.hlsl"))
        {
            Debug::Log("Shader was nullptr. Loading default shader.");
            LoadShadersAndInputLayout();
        }
        else LoadShadersAndInputLayout(m_shaderPath);
    }

    m_shader->Data.DiffuseMaterial = m_diffuse;
    m_shader->Data.SpecularMaterial = m_specular;
    m_shader->Data.AmbientMaterial = m_ambient;
    m_shader->Data.HasNormalTexture = m_normalTex != nullptr;
    m_shader->Data.HasDiffuseTexture = m_diffuseTex != nullptr;
    m_shader->Data.HasSpecularTexture = m_specularTex != nullptr;
    m_shader->Data.SpecularIntensity = m_specular.w;

    return &m_shader->Data;
}
