#pragma once
#include "Component.h"
#include <vector>

enum CameraType
{
	LOOKAT,
	FREE
};

class CameraComponent : public Component
{
private:
	static std::vector<CameraComponent*> s_Cameras;
	static CameraComponent* s_Current;
public:
	static CameraComponent* GetCurrentCamera() { return s_Current; }
	CameraComponent() : Component()
	{
		m_settings = ENABLED;
		m_fov = 90.0f;
		m_nearClippingPlane = 0.01f;
		m_farClippingPlane = 1000.0f;
		m_viewTarget = XMFLOAT3(0.0f, 0.0f, 0.0f);
		if (s_Cameras.size() == 0) 
		{ s_Current = this; }
		s_Cameras.push_back(this);
	}
	virtual ~CameraComponent()
	{
		for (size_t i = 0; i < s_Cameras.size(); i++)
		{
			if (s_Cameras[i] == this)
			{
				s_Cameras.erase(s_Cameras.begin() + i);
			}
		}

		if (s_Current == this) s_Current = nullptr;
	}

	CameraType m_cameraType = LOOKAT;

	float m_fov;
	float m_nearClippingPlane;
	float m_farClippingPlane;
	XMFLOAT3 m_viewTarget;
	
	void UpdateCameraInfo();
	void SetCurrent() { s_Current = this; };
	static void ClearStaticVariables() { s_Cameras.clear(); }
	static void ChangeCamera(int index)
	{
		if (index > s_Cameras.size() - 1 || index < 0)
		{
			return;
		}
		else s_Current = s_Cameras[index];
	}

};

