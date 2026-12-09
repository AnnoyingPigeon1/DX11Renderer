#pragma once
#include "Component.h"

class CameraControllerComponent : public Component
{
	float m_speed = 5.0f;
	float m_torque = 90.0f;
	float m_pitch = 0.0f;
	float m_yaw = 0.0f;

public:
	CameraControllerComponent();
	~CameraControllerComponent() { m_cam = nullptr; }

	class CameraComponent* m_cam;
	virtual void Update(const float& deltaTime) override;
};

