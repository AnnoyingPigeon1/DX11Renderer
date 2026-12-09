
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
    float4 color : COLOR0;
    float4 worldNormal : NORMAL;
    float4 worldBinormal : BINORMAL;
    float4 worldTangent : TANGENT;
    float3 worldPosition : POSITION0;
    float2 uv : TEXCOORD;
};

VS_Out VS_main(float3 Position : POSITION, float3 Normal : NORMAL, float2 UV : TEXCOORD)
{
    VS_Out output = (VS_Out) 0;
    output.position = mul(float4(Position, 1.0f), World);
    output.worldPosition = float3(output.position.xyz);
    output.position = mul(output.position, View);
    output.position = mul(output.position, Projection);
    
    output.worldNormal = mul(float4(Normal, 0.0f), World);
    output.worldNormal = normalize(output.worldNormal);
    //output.worldBinormal = mul(float4(Binormal, 0.0f), World);
    //output.worldTangent = mul(float4(Tangent, 0.0f), World);
    output.uv = UV;
    
    //output.color = saturate(DiffuseLight * DiffuseMaterial * lightIntensity);
    
    return output;
}

float3 CalculateDiffuse(float3 Color, float Cosine)
{
    return saturate(Color.rgb * Cosine);
}

float3 CalculateSpecular(float3 Color, float3 Position, float4 LightDirection, float4 Normal, float Cosine)
{
    float3 specularColor = float3(0.0f, 0.0f, 0.0f);
    float3 eyeLightDir = normalize((float3) CameraPosition - Position);
    float3 reflection = normalize(reflect(-LightDirection.rgb, Normal.rgb));
    float reflectionFactor = saturate(dot(eyeLightDir, reflection.xyz)) * (Cosine > 0); //Multiply by cosine to avoid specular highlight in dark areas.
    if (reflectionFactor > 0)
    {
        reflectionFactor = pow(reflectionFactor, SpecularIntensity);
        specularColor = Color * SpecularLight.rgb * reflectionFactor;
    }
    
    return specularColor.rgb;

}

float3 CalculateSpecularBP(float3 Color, float3 Position, float4 LightDirection, float4 Normal, float Cosine)
{
    float3 specularColor = float3(0.0f, 0.0f, 0.0f);
    
    float3 viewDir = normalize(CameraPosition.xyz - Position);
    float3 halfVector = normalize(viewDir + LightDirection.xyz);
    float reflectionFactor = saturate(dot(Normal.xyz, halfVector)); // * (Cosine > 0); //Multiply by cosine to avoid specular highlight in dark areas.
    
    if (reflectionFactor > 0)
    {
        reflectionFactor = pow(reflectionFactor, SpecularIntensity); // SpecularIntensity;
        specularColor = Color * reflectionFactor;
    }
    
    return specularColor.rgb;
}

float4 PS_main(VS_Out input) : SV_TARGET
{
    //Calculate constants that will not change on each lighting pass. 
    const float4 c_Normal = normalize(input.worldNormal);
    const float4 c_LightDir = normalize(-DirectionalLight);
    const float c_Cosine = saturate(dot(c_Normal, c_LightDir));
    const float4 c_DiffuseTexel = HasDiffuseTexture ? DiffuseTex.Sample(BilinearSampler, input.uv) : EmptyTexture.Sample(BilinearSampler, input.uv);
    clip((c_DiffuseTexel.a * DiffuseMaterial.a) - 0.01f);
    
    const float4 c_SpecularTexel = SpecularTex.Sample(BilinearSampler, input.uv) * (HasSpecularTexture > 0);
    const float4 c_NormalTexel = NormalTex.Sample(BilinearSampler, input.uv) * (HasNormalTexture > 0);
    
    
    
    //Begin with Directional Light.
    const float3 c_Diffuse = CalculateDiffuse(c_DiffuseTexel.rgb * DiffuseMaterial.rgb * DiffuseLight.rgb, c_Cosine);
    const float3 c_Specular = CalculateSpecularBP(c_SpecularTexel.rgb * SpecularMaterial.rgb * SpecularLight.rgb, input.worldPosition, c_LightDir, c_Normal, c_Cosine);
    
    float3 finalLighting = float4(0.0f, 0.0f, 0.0f, 0.0f);
    finalLighting = c_Diffuse.rgb + (c_DiffuseTexel.rgb * (AmbientLight.rgb * AmbientMaterial.rgb)).rgb + c_Specular.rgb;
    
    for (uint i = 0; i < 8; i++)
    {
        PointLight Light = Lights[i];
            
        if (Light.Attenuation.Range > 0.0f)
        {
            float3 lightToPixel = (float3) Light.Position - input.worldPosition;
            float lightDistance = length(lightToPixel); //Calculate the distance now instead of normalizing since this will be needed for attenuation.
    
    
            float3 ambient = c_DiffuseTexel.rgb * (Light.Ambient.rgb * AmbientMaterial.rgb);
            if (lightDistance > Light.Attenuation.Range)
            {
                finalLighting.rgb += ambient.rgb;
            }
            else
            {
                lightToPixel /= lightDistance;
                float cosine = saturate(dot((float) c_Normal, lightToPixel));
    
                float3 diffuseColor = CalculateDiffuse(c_DiffuseTexel.rgb * Light.Diffuse.rgb * DiffuseMaterial.rgb, cosine);
                float3 specularColor = CalculateSpecularBP(c_SpecularTexel.rgb * SpecularMaterial.rgb, input.worldPosition, float4(lightToPixel, 0.0f), c_Normal, cosine);
                finalLighting.rgb += saturate((diffuseColor.rgb + ambient.rgb + specularColor.rgb) / Light.Attenuation.GetFalloffFactor(lightDistance));
            }
        }
        
    }
    
    //Return final color.
    return float4(finalLighting.rgb, saturate(c_DiffuseTexel.a * DiffuseMaterial.a));
}
