#include "GODX.h"
#include <string>
#include "DDSTextureLoader.h"
#include "MeshComponent.h"
#include "CameraComponent.h"
#include "CameraControllerComponent.h"
#include "SkyboxComponent.h"
#include <iomanip>
#include "Random.h"
#include "json.hpp"
//#define RETURNFAIL(x) if(FAILED(x)) return x;
#define ThrowOnFail(x) if(FAILED(x)) throw new std::exception;

ID3D11Device* GODX::s_Device = nullptr;
D3D11_VIEWPORT GODX::s_Viewport = D3D11_VIEWPORT();
ID3D11DeviceContext* GODX::s_DeviceContext = nullptr;
PerFrameData GODX::s_FrameData = PerFrameData();
ID3D11RasterizerState* GODX::s_BackFaceCull = nullptr;
ID3D11RasterizerState* GODX::s_FrontFaceCull = nullptr;
ID3D11RasterizerState* GODX::s_NoCull = nullptr;
ID3D11RasterizerState* GODX::s_Wireframe = nullptr;
bool GODX::s_WireFrameEnabled = false;

//Callback for Window Messages.
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT ps;
    HDC hdc;

    switch (message)
    {
    case WM_PAINT:
        hdc = BeginPaint(hWnd, &ps);
        EndPaint(hWnd, &ps);
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }

    return 0;
}

HRESULT GODX::Initialise(HINSTANCE hInstance, int nShowCmd)
{
    HRESULT hr = S_OK;

    hr = CreateWindowHandle(hInstance, nShowCmd);
    if (FAILED(hr)) return E_FAIL;

    hr = CreateD3DDevice();
    if (FAILED(hr)) return E_FAIL;

    hr = CreateSwapChainAndFrameBuffer();
    if (FAILED(hr)) return E_FAIL;

    //hr = InitShadersAndInputLayout();
    //if (FAILED(hr)) return E_FAIL;

    hr = InitPipelineVariables();
    if (FAILED(hr)) return E_FAIL;

    hr = InitRunTimeData();
    if (FAILED(hr)) return E_FAIL;

    return hr;
}

HRESULT GODX::CreateWindowHandle(HINSTANCE hInstance, int nCmdShow)
{
    const wchar_t* windowName  = L"GODX";

    WNDCLASSW wndClass;
    wndClass.style = 0;
    wndClass.lpfnWndProc = WndProc;
    wndClass.cbClsExtra = 0;
    wndClass.cbWndExtra = 0;
    wndClass.hInstance = 0;
    wndClass.hIcon = 0;
    wndClass.hCursor = 0;
    wndClass.hbrBackground = 0;
    wndClass.lpszMenuName = 0;
    wndClass.lpszClassName = windowName;

    RegisterClassW(&wndClass);

    m_windowHandle = CreateWindowExW(0, windowName, windowName, WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 
        m_WindowWidth, _WindowHeight, nullptr, nullptr, hInstance, nullptr);

    return S_OK;
}

HRESULT GODX::CreateD3DDevice()
{
    HRESULT hr = S_OK;

    D3D_FEATURE_LEVEL featureLevels[] = {
        D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0,
    };

    ID3D11Device* baseDevice;
    ID3D11DeviceContext* baseDeviceContext;

    DWORD createDeviceFlags = 0;
#ifdef _DEBUG
    // If we're building for Debug, contain device warnings and errors
    // These are output to the visual studio console
    createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif
    hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT | createDeviceFlags, featureLevels, ARRAYSIZE(featureLevels), D3D11_SDK_VERSION, &baseDevice, nullptr, &baseDeviceContext);
    if (FAILED(hr)) return hr;

    ///////////////////////////////////////////////////////////////////////////////////////////////

    hr = baseDevice->QueryInterface(__uuidof(ID3D11Device), reinterpret_cast<void**>(&s_Device));
    hr = baseDeviceContext->QueryInterface(__uuidof(ID3D11DeviceContext), reinterpret_cast<void**>(&s_DeviceContext));

    baseDevice->Release();
    baseDeviceContext->Release();

    ///////////////////////////////////////////////////////////////////////////////////////////////

    hr = s_Device->QueryInterface(__uuidof(IDXGIDevice), reinterpret_cast<void**>(&m_dxgiDevice));
    if (FAILED(hr)) return hr;

    IDXGIAdapter* dxgiAdapter;
    hr = m_dxgiDevice->GetAdapter(&dxgiAdapter);
    hr = dxgiAdapter->GetParent(__uuidof(IDXGIFactory2), reinterpret_cast<void**>(&m_dxgiFactory));
    dxgiAdapter->Release();

    return S_OK;
}

HRESULT GODX::CreateSwapChainAndFrameBuffer()
{
    HRESULT hr = S_OK;

    //Initiaise SwapChain.
    DXGI_SWAP_CHAIN_DESC1 swapChainDesc;
    swapChainDesc.Width = 0; // Defer to WindowWidth
    swapChainDesc.Height = 0; // Defer to WindowHeight
    swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; //FLIP* modes don't support sRGB backbuffer
    swapChainDesc.Stereo = FALSE;
    swapChainDesc.SampleDesc.Count = 1;
    swapChainDesc.SampleDesc.Quality = 0;
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDesc.BufferCount = 2;
    swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
    swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
    swapChainDesc.Flags = 0;

    hr = m_dxgiFactory->CreateSwapChainForHwnd(s_Device, m_windowHandle, &swapChainDesc, nullptr, nullptr, &m_swapChain);
    if (FAILED(hr)) return hr;

    ///////////////////////////////////////////////////////////////////////////////////////////////
    //Initialise Frame Buffer.
    ID3D11Texture2D* frameBuffer = nullptr;

    hr = m_swapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&frameBuffer));
    if (FAILED(hr)) return hr;

    D3D11_RENDER_TARGET_VIEW_DESC framebufferDesc = {};
    framebufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB; //sRGB render target enables hardware gamma correction
    framebufferDesc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;

    hr = s_Device->CreateRenderTargetView(frameBuffer, &framebufferDesc, &m_frameBufferView);

    //Initialise Depth Buffer.
    D3D11_TEXTURE2D_DESC depthBufferDesc = {};
    frameBuffer->GetDesc(&depthBufferDesc);

    depthBufferDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    depthBufferDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

    hr = s_Device->CreateTexture2D(&depthBufferDesc, nullptr, &m_depthStencilBuffer);
    if (FAILED(hr)) return hr;
    hr = s_Device->CreateDepthStencilView(m_depthStencilBuffer, nullptr, &m_depthStencilView);
    if (FAILED(hr)) return hr;

    frameBuffer->Release();

    return hr;
}

HRESULT GODX::InitPipelineVariables()
{
    HRESULT hr = S_OK;

    //Input Assembler
    s_DeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    //Rasterizer
    D3D11_RASTERIZER_DESC backCullDesc = {};
    backCullDesc.FillMode = D3D11_FILL_SOLID;
    backCullDesc.CullMode = D3D11_CULL_BACK;
    

    hr = s_Device->CreateRasterizerState(&backCullDesc, &s_BackFaceCull);
    if (FAILED(hr)) return hr;

    D3D11_RASTERIZER_DESC frontCullDesc = {};
    frontCullDesc.FillMode = D3D11_FILL_SOLID;
    frontCullDesc.CullMode = D3D11_CULL_FRONT;

    hr = s_Device->CreateRasterizerState(&frontCullDesc, &s_FrontFaceCull);
    if (FAILED(hr)) return hr;

    D3D11_RASTERIZER_DESC noCullDesc = {};
    noCullDesc.FillMode = D3D11_FILL_SOLID;
    noCullDesc.CullMode = D3D11_CULL_NONE;

    hr = s_Device->CreateRasterizerState(&noCullDesc, &s_NoCull);
    if (FAILED(hr)) return hr;

    D3D11_RASTERIZER_DESC wireframeDesc = {};
    wireframeDesc.FillMode = D3D11_FILL_WIREFRAME;
    wireframeDesc.CullMode = D3D11_CULL_NONE;

    hr = s_Device->CreateRasterizerState(&wireframeDesc, &s_Wireframe);
    if (FAILED(hr)) return hr;
    
    //Viewport Values
    s_Viewport = { 0.0f, 0.0f, (float)m_WindowWidth, (float)_WindowHeight, 0.0f, 1.0f };
    s_DeviceContext->RSSetViewports(1, &s_Viewport);

    //Per Frame Buffer
    D3D11_BUFFER_DESC pfBufferDesc = {};
    pfBufferDesc.ByteWidth = sizeof(PerFrameData);
    pfBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    pfBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    pfBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    hr = s_Device->CreateBuffer(&pfBufferDesc, nullptr, &mc_pfBuffer);
    if (FAILED(hr)) { return hr; }

    s_DeviceContext->VSSetConstantBuffers(0, 1, &mc_pfBuffer);
    s_DeviceContext->PSSetConstantBuffers(0, 1, &mc_pfBuffer);

    D3D11_BUFFER_DESC poBufferDesc = {};
    poBufferDesc.ByteWidth = sizeof(MaterialData);
    poBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
    poBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    poBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    hr = s_Device->CreateBuffer(&poBufferDesc, nullptr, &mc_poBuffer);
    if (FAILED(hr)) return hr;

    s_DeviceContext->VSSetConstantBuffers(1, 1, &mc_poBuffer);
    s_DeviceContext->PSSetConstantBuffers(1, 1, &mc_poBuffer);

    D3D11_SAMPLER_DESC bilinearSamplerDesc = {};
    bilinearSamplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
    bilinearSamplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    bilinearSamplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    bilinearSamplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    bilinearSamplerDesc.MaxLOD = 1;
    bilinearSamplerDesc.MinLOD = 0;

    hr = s_Device->CreateSamplerState(&bilinearSamplerDesc, &m_bilinearSamplerState);
    s_DeviceContext->PSSetSamplers(0, 1, &m_bilinearSamplerState);
    if (FAILED(hr)) return hr;

    D3D11_BLEND_DESC blendDesc{};
    blendDesc.RenderTarget[0].BlendEnable = TRUE;
    blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_COLOR;
    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_BLEND_FACTOR;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

    s_Device->CreateBlendState(&blendDesc, &m_blendState);
    s_DeviceContext->OMSetBlendState(m_blendState, NULL, NULL);

    return S_OK;
}

HRESULT GODX::InitRunTimeData()
{
    for (size_t i = 0; i < sizeof(s_FrameData.Lights) / sizeof(PointLight); i++)
    {
        PointLight light;
        light.Diffuse = XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f);
        s_FrameData.Lights[i] = light;
    }

    //Camera
    float aspect = s_Viewport.Width / s_Viewport.Height;
    //Materials and Lighting.
    s_FrameData.DiffuseLight = XMFLOAT4(0.5f, 0.5f, 0.5f, 1.0f);
    s_FrameData.AmbientLight = XMFLOAT4(0.1f, 0.1f, 0.1f, 1.0f);
    s_FrameData.SpecularLight = XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);

    PointLight Light;
    Light.Attenuation = { 0.0f, 0.0f, 0.05f, 300.0f };
    Light.Position = XMFLOAT4(0.0f, 6.0f, 0.0f, 1.0f);
    Light.Ambient = XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f);
    Light.Diffuse = XMFLOAT4(0.05f, 0.2f, 0.5f, 1.0f);
    Light.Attenuation.Constant = 0.0f;
    Light.Attenuation.Linear = 0.0f;
    Light.Attenuation.Quadratic = 0.05f;
    s_FrameData.Lights[0] = Light;


    HRESULT hr;
    hr = CreateDDSTextureFromFile(s_Device, L"Textures\\missing_COLOR.dds", nullptr, &m_defaultTexture);
    s_DeviceContext->PSSetShaderResources(3, 1, &m_defaultTexture);

    //LoadFromFile(L"Scene.json");

    SceneObject* submarine = new SceneObject();
    MeshComponent* mesh = submarine->AddComponent<MeshComponent>();
    mesh->LoadMesh("Models/Submarine/LowPolySubmarine.obj", true);
    mesh->m_material->LoadShadersAndInputLayout();
    mesh->m_material->LoadTexture(s_Device, L"Textures\\Submarine_COLOR.dds", Diffuse);
    mesh->m_material->LoadTexture(s_Device, L"Textures\\Submarine_SPEC.dds", Specular);
    mesh->m_material->LoadTexture(s_Device, L"Textures\\Crate_NRM.dds", Normal);
    mesh->m_material->m_diffuse.w = 1.0f;
    mesh->m_material->m_specular.w = 500.0f;
    m_objects.push_back(submarine);

    SceneObject* rockPuncher = new SceneObject();
    mesh = rockPuncher->AddComponent<MeshComponent>();
    mesh->m_material->LoadShadersAndInputLayout();
    mesh->LoadMesh("Models/RockPuncher/RockPuncher.obj");
    mesh->m_material->LoadTexture(s_Device, L"Textures\\RockPuncher_COLOR.dds", Diffuse);
    mesh->m_material->LoadTexture(s_Device, L"Textures\\RockPuncher_Spec.dds", Specular);
    rockPuncher->SetLocation(XMFLOAT3(1.5f, 0.0f, 1.5f));
    rockPuncher->SetScale(XMFLOAT3(2.5f, 2.5f, 2.5f));
    rockPuncher->SetRotation(XMFLOAT3(0.0f, Random::GetRandomRange(0.0f, 360.0f), 0.0f));
    m_objects.push_back(rockPuncher);
    
    SceneObject* sand = new SceneObject();
    mesh = sand->AddComponent<MeshComponent>();
    mesh->m_material->LoadShadersAndInputLayout();
    mesh->m_material->LoadTexture(s_Device, L"Textures\\Sand_COLOR.dds", Diffuse);
    mesh->m_material->LoadTexture(s_Device, L"Textures\\Sand_SPEC.dds", Specular);
    mesh->LoadMesh("Models/3DSMax/cube.obj", false);
    sand->SetLocation(XMFLOAT3(0.0f, -1.0f, 0.0f));
    sand->SetScale(XMFLOAT3(2.6f, 1.0f, 2.6f));
    m_objects.push_back(sand);

    for (int i = 0; i < 20; i++)
    {
        SceneObject* seaweed = new SceneObject();
        mesh = seaweed->AddComponent<MeshComponent>();
        mesh->LoadMesh("Models/Seaweed/Seaweed.obj");
        mesh->m_material->LoadShadersAndInputLayout();
        mesh->m_material->LoadTexture(s_Device, L"Textures\\Seaweed_COLOR.dds", Diffuse);
        mesh->m_material->m_diffuse.w = 0.9f;
        mesh->m_material->m_specular.w = 0.0f;
        mesh->m_material->m_cullType = NONE;
        seaweed->SetLocation(XMFLOAT3(Random::GetRandomRange(-2.5f, 2.5f), 0.0f, Random::GetRandomRange(-2.5f, 2.5f)));
        seaweed->SetScale(XMFLOAT3(Random::GetRandomRange(0.4f, 1.0f), Random::GetRandomRange(0.8f, 1.2f), Random::GetRandomRange(0.4f, 1.0f)));
        seaweed->SetRotation(XMFLOAT3(0.0f, Random::GetRandomRange(0.0f, 360.0f), 0.0f));
        m_objects.push_back(seaweed);
    }

    for (int i = 0; i < 5; i++)
    {
        SceneObject* seaSlug = new SceneObject();
        mesh = seaSlug->AddComponent<MeshComponent>();
        mesh->LoadMesh("Models/SeaSlug/SeaSlug.obj");
        mesh->m_material->LoadShadersAndInputLayout();
        mesh->m_material->LoadTexture(s_Device, L"Textures\\SeaSlug_COLOR.dds", Diffuse);
        mesh->m_material->LoadTexture(s_Device, L"Textures\\SeaSlug_SPEC.dds", Specular);
        seaSlug->SetLocation(XMFLOAT3(Random::GetRandomRange(-2.5f, 2.5f), -0.1f, Random::GetRandomRange(-2.5f, 2.5f)));
        seaSlug->SetRotation(XMFLOAT3(0.0f, Random::GetRandomRange(0.0f, 360.0f), 0.0f));
        
        PointLight light;
        light.Position = XMFLOAT4(seaSlug->GetLocation().x, seaSlug->GetLocation().y, seaSlug->GetLocation().z, 1.0f);
        light.Diffuse = XMFLOAT4(Random::GetRandomRange(0.0f, 0.2f), Random::GetRandomRange(0.2f, 0.5f), Random::GetRandomRange(0.0f, 0.2f), 1.0f);
        light.Attenuation.Quadratic = 0.02f;
        light.Attenuation.Linear = 0.2f;
        s_FrameData.Lights[i + 1] = light;
        m_objects.push_back(seaSlug);
    }

    //s_FrameData.Lights[1].Position = XMFLOAT4(0.0f, 1.0f, 0.0f, 1.0f);
    //s_FrameData.Lights[1].Diffuse = XMFLOAT4(0.1f, 1.0f, 0.15f, 1.0f);
    //s_FrameData.Lights[1].Attenuation.Linear = 0.01f;
    //s_FrameData.Lights[1].Attenuation.Quadratic = 0.01f;

    SceneObject* Camera1 = new SceneObject();
    CameraComponent* cam = Camera1->AddComponent<CameraComponent>();
    cam->SetCurrent();
    cam->m_cameraType = FREE;
    cam->m_fov = 60.0f;

    SceneObject* Camera2 = new SceneObject();
    cam = Camera2->AddComponent<CameraComponent>();
    cam->m_cameraType = FREE;
    cam->m_fov = 60.0f;

    Camera1->SetLocation({ 0.0f, 2.0f, -4.0f });
    Camera1->AddComponent<CameraControllerComponent>();
    Camera2->SetLocation({ 0.0f, 2.0f, 4.0f });
    Camera2->AddComponent<CameraControllerComponent>();
    m_objects.push_back(Camera1);
    m_objects.push_back(Camera2);

    SceneObject* skybox = new SceneObject();
    skybox->AddComponent<SkyboxComponent>();
    Camera1->SetScale(XMFLOAT3(1, 1, 1));

    m_objects.push_back(skybox);
    
    return hr;
}

GODX::~GODX()
{
    if(s_DeviceContext)s_DeviceContext->Release();
    if(s_Device)s_Device->Release();
    if(m_dxgiDevice)m_dxgiDevice->Release();
    if(m_dxgiFactory)m_dxgiFactory->Release();
    if(m_frameBufferView)m_frameBufferView->Release();
    if(m_swapChain)m_swapChain->Release();
    if(m_depthStencilBuffer)m_depthStencilBuffer->Release();
    if (m_depthStencilView)m_depthStencilView->Release();
    if (s_BackFaceCull) s_BackFaceCull->Release();
    if (s_FrontFaceCull) s_FrontFaceCull->Release();
    if (s_NoCull) s_NoCull->Release();
    if (s_Wireframe) s_Wireframe->Release();
    if (m_bilinearSamplerState) m_bilinearSamplerState->Release();
    if (mc_poBuffer) mc_poBuffer->Release();
    if (m_skyboxDepthStencilBuffer) m_skyboxDepthStencilBuffer->Release();
    if (m_blendState) m_blendState->Release();
    if (m_defaultTexture) m_defaultTexture->Release(); 
    MeshComponent::ClearStaticVariables();
    SkyboxComponent::ClearStaticVariables();
    CameraComponent::ClearStaticVariables();

    if(mc_pfBuffer)mc_pfBuffer->Release();

    for(SceneObject* object : m_objects)
    {
        if (object != nullptr)
        {
            delete object;
            object = nullptr;
        }

    }
    m_objects.clear();
    //if(m_mesh) delete m_mesh;
    //if(m_pyramidMesh) delete m_pyramidMesh;
}

void GODX::LoadFromFile(LPCWSTR FilePath)
{
    using json = nlohmann::json;
    
    json jsonFile;

    std::ifstream stream(FilePath);
    if (stream.bad())
    {
        MessageBoxW(m_windowHandle, L"Tried to open JSON file which did not exist!", NULL, NULL);
        return;
    }

    jsonFile = jsonFile.parse(stream);
    
    json& objects = jsonFile["SceneObjects"]; //Get SceneObjects from JSON File.
    for (size_t i = 0; i < objects.size(); i++)
    {
        SceneObject* so = new SceneObject();
        json& objectDesc = objects.at(i);
        
        json& mesh = objectDesc["Mesh"];
        if (!mesh.empty())
        {
            MeshComponent* meshComp = so->AddComponent<MeshComponent>();
            std::string meshPath = mesh["Path"];
            if (!meshPath.empty())
            {
                meshComp->LoadMesh(meshPath.c_str());
                std::string shaderPath = mesh["Shader"];
                if (shaderPath.empty()) break;
                std::wstring wstr = std::wstring(shaderPath.begin(), shaderPath.end());
                meshComp->m_material->LoadShadersAndInputLayout(wstr.c_str());

                bool hasTextures = false;
                std::string texturePath = mesh["DiffuseTexture"];
                if (!texturePath.empty())
                    meshComp->m_material->LoadTexture(s_Device, std::wstring(texturePath.begin(), texturePath.end()).c_str(), Diffuse);

                texturePath = mesh["SpecularTexture"];
                if (!texturePath.empty())
                    meshComp->m_material->LoadTexture(s_Device, std::wstring(texturePath.begin(), texturePath.end()).c_str(), Specular);
            }
        }

        m_objects.push_back(so);
    }

}

void GODX::UpdateObjects()
{ 
    auto currentTime = std::chrono::steady_clock::now();

    float deltaTime = std::chrono::duration_cast<std::chrono::microseconds>(currentTime - previousTime).count() / 1000000.0f;
    previousTime = currentTime;

    if (deltaTime >= 1) deltaTime = 1.0;

    for (SceneObject* so : m_objects)
    {
        so->Update(deltaTime);
    }

    static float simpleCount = 0.0f;
    simpleCount += deltaTime;
    float sinCount = sinf(simpleCount);


    m_objects[0]->m_transform.SetRotation(XMFLOAT3(sinCount * 6.0f, sinCount * 7.5f, sinCount * 5.0f));
    m_objects[0]->m_transform.SetLocation(XMFLOAT3(0.0f, 2 + sinCount, 0.0f));

    if (GetAsyncKeyState(VK_F1) & 0x0001) s_WireFrameEnabled = true;
    else if (GetAsyncKeyState(VK_F2) & 0x0001)  s_WireFrameEnabled = false;
}

void GODX::DrawObjects()
{
    //Present unbinds render target, so rebind and clear at start of each frame
    float backgroundColor[4] = { 0.025f, 0.025f, 0.025f, 1.0f };
    s_DeviceContext->OMSetRenderTargets((UINT8)1, &m_frameBufferView, m_depthStencilView);
    s_DeviceContext->ClearRenderTargetView(m_frameBufferView, backgroundColor);
    s_DeviceContext->ClearDepthStencilView(m_depthStencilView, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

    //Create Subresource to load vertex/index buffers into.
    D3D11_MAPPED_SUBRESOURCE mappedSubresource;

    CameraComponent::GetCurrentCamera()->UpdateCameraInfo();


    std::vector<std::pair<SceneObject*, float>> transparentObjects;
    for (SceneObject* object : m_objects)
    {
        if (object->Render(s_DeviceContext, mc_poBuffer, mc_pfBuffer, &s_FrameData, &mappedSubresource))
        {
            transparentObjects.push_back(std::pair<SceneObject*, float>(object, 0.0f));
        }
        else continue;
    }

    for (size_t i = 0; i < transparentObjects.size(); i++) //Calulate distance from camera for each transparent object.
    {
        XMVECTOR length = XMVector3LengthEst(transparentObjects[i].first->m_transform.GetLocationVector() - CameraComponent::GetCurrentCamera()->GetOwner()->m_transform.GetLocationVector());
        transparentObjects[i].second = length.m128_f32[0];
    }


    float maxDistance = 0.0f;
    int index = 0;
    while (transparentObjects.size() != 0)
    {
        for (int i = 0; i < transparentObjects.size(); i++)
        {
            if (maxDistance < transparentObjects[i].second)
            {
                index = i;
                maxDistance = transparentObjects[i].second;
            }
        }

        transparentObjects[index].first->Render(s_DeviceContext, mc_poBuffer, mc_pfBuffer, &s_FrameData, &mappedSubresource, m_blendState);
        transparentObjects.erase(transparentObjects.begin() + index);

        maxDistance = 0.0f;
        index = 0;
    }
    //Present Backbuffer to screen
    m_swapChain->Present(0, 0);
}

