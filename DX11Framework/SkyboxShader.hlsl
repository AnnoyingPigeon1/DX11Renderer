struct Attenuation
{
    float Constant;
    float Linear;
    float Quadratic;
    float Range;
    
    float GetFalloffFactor(float Distance)
    {
        return Constant + (Linear * Distance) + (Quadratic * pow(Distance, 2));
    }
};

struct PointLight
{
    Attenuation Attenuation;
    float4 Position;
    float4 Diffuse;
    float4 Ambient;
};


Texture2D DiffuseTex : register(t0);
Texture2D SpecularTex : register(t1);
Texture2D NormalTex : register(t2);
Texture2D EmptyTexture : register(t3);
TextureCube SkyboxTexture : register(t4);
SamplerState BilinearSampler : register(s0);

cbuffer PerFrameBuffer : register(b0)
{
    float4x4 Projection;
    float4x4 View;
    float4x4 World;
    float4 CameraPosition;
    PointLight Lights[8];
	
    float4 DiffuseLight;
    float4 SpecularLight;
    float4 AmbientLight;
	
    float4 DirectionalLight;
}

cbuffer PerObjectBuffer : register(b1)
{
    float4 DiffuseMaterial;
    float4 SpecularMaterial;
    float4 AmbientMaterial;
    
    float SpecularIntensity;
    uint HasDiffuseTexture;
    uint HasSpecularTexture;
    uint HasNormalTexture;
}

struct VS_Out
{
    float4 position : SV_POSITION;
    float3 texCoord : TEXCOORD;
};

VS_Out VS_main(float3 Position : POSITION, float3 Normal : NORMAL, float2 UV : TEXCOORD)
{
    VS_Out output;
    
    
    output.position = mul(float4(Position, 1.0f), World);
    output.position = mul(output.position, View);
    output.position = mul(output.position, Projection);
    
    output.position = output.position.xyww;
    output.texCoord = Position;
    return output;
    
}

float4 PS_main(VS_Out input) : SV_TARGET
{
    return SkyboxTexture.Sample(BilinearSampler, float3(input.texCoord));
    
}