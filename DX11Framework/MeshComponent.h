#pragma once
#include "Component.h"
#include "Material.h"
#include "OBJLoader.h"
#include <unordered_map>

class MeshComponent : public Component
{
private:
	static std::unordered_map<size_t, MeshData> s_Meshes;
public:
	MeshComponent()
	{
		m_settings |= RENDER;
		m_mesh = nullptr;
		m_material = new Material();
	}
	MeshComponent(Material* Material)
	{
		m_settings |= RENDER;
		m_mesh = nullptr;
		m_material = Material;
	}

	~MeshComponent()
	{
		if (m_material == nullptr) delete m_material;
		m_mesh = nullptr;
	}
public:

	Material* m_material;
	size_t m_meshKey = 0;
	MeshData* m_mesh;

	virtual bool Render(ID3D11DeviceContext* DeviceContext, ID3D11Buffer* PerObjectBuffer, ID3D11Buffer* PerFrameBuffer,
		struct PerFrameData* FrameData, D3D11_MAPPED_SUBRESOURCE* Subresource, ID3D11BlendState* TransparentBlendState = nullptr) override;
	void LoadMesh(const char* FilePath, bool InvertTexCoords = true);

	static void ClearStaticVariables() { s_Meshes.clear();}
	
protected:
	void SetCullState(ID3D11DeviceContext* DeviceContext);
	bool SetTransparency(ID3D11BlendState* TransparentBlendState, ID3D11DeviceContext* DeviceContext);
	void WriteToObjectBuffer(ID3D11DeviceContext* DeviceContext, ID3D11Buffer* PerObjectBuffer, D3D11_MAPPED_SUBRESOURCE* poSubresource);
	void WriteToFrameBuffer(ID3D11DeviceContext* DeviceContext, ID3D11Buffer* PerFrameBuffer, D3D11_MAPPED_SUBRESOURCE* Subresource, PerFrameData* FrameData);

	virtual void SetBuffersAndShaders(ID3D11DeviceContext* DeviceContext, Shader* Shader);

private:;
};

