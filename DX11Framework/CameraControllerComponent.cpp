#include "CameraControllerComponent.h"
#include "CameraComponent.h"
#include "SceneObject.h"
#include <WinUser.h>

CameraControllerComponent::CameraControllerComponent() : Component(ENABLED | UPDATE)
{
    m_speed = 5.0f;
    m_torque = 90.0f;
    m_cam = nullptr;
}

void CameraControllerComponent::Update(const float& deltaTime)
{
    if (GetAsyncKeyState('1')) CameraComponent::ChangeCamera(0);
    if (GetAsyncKeyState('2')) CameraComponent::ChangeCamera(1);
    if (GetAsyncKeyState('3')) CameraComponent::ChangeCamera(2);
    if (GetAsyncKeyState('4')) CameraComponent::ChangeCamera(3);
    if (GetAsyncKeyState('5')) CameraComponent::ChangeCamera(4);
    if (GetAsyncKeyState('6')) CameraComponent::ChangeCamera(5);
    if (GetAsyncKeyState('7')) CameraComponent::ChangeCamera(6);
    if (GetAsyncKeyState('8')) CameraComponent::ChangeCamera(7);

    CameraComponent* cam = GetOwner()->GetComponent<CameraComponent>();

    if (cam == nullptr) return;
    if (cam != CameraComponent::GetCurrentCamera()) return;

    if (GetAsyncKeyState(VK_LEFT))
    {
        m_yaw -= m_torque * deltaTime;
    }
    if (GetAsyncKeyState(VK_RIGHT))
    {
        m_yaw += m_torque * deltaTime;
    }
    if (GetAsyncKeyState(VK_UP))
    {
        m_pitch -= m_torque * deltaTime;
    }
    if (GetAsyncKeyState(VK_DOWN))
    {
        m_pitch += m_torque * deltaTime;
    }

    GetOwner()->SetRotation(XMFLOAT3(m_pitch , m_yaw, 0.0f));


    XMFLOAT2 direction = {};
    if (GetAsyncKeyState('w') || GetAsyncKeyState('W'))
        direction.y = -1.0f;
    else if (GetAsyncKeyState('s') || GetAsyncKeyState('S'))
        direction.y = 1.0f;
    if (GetAsyncKeyState('a') || GetAsyncKeyState('A'))
        direction.x = -1.0f;
    else if (GetAsyncKeyState('d') || GetAsyncKeyState('D'))
        direction.x = 1.0f;

    if (direction.x != 0.0f || direction.y != 0.0f)
    {
        XMStoreFloat2(&direction, XMVector2NormalizeEst(XMLoadFloat2(&direction)));
        if (direction.x != 0)
        {
            XMFLOAT3 newPos{};
            XMStoreFloat3(&newPos, GetOwner()->m_transform.GetLocationVector() + (GetOwner()->m_transform.GetRightVector() * m_speed * deltaTime * direction.x));
            GetOwner()->SetLocation(newPos);
        }
        if (direction.y != 0)
        {
            XMFLOAT3 newPos{};
            XMStoreFloat3(&newPos, GetOwner()->m_transform.GetLocationVector() - (GetOwner()->m_transform.GetForwardVector() * m_speed * deltaTime * direction.y));
            GetOwner()->SetLocation(newPos);
        }
    }
}
