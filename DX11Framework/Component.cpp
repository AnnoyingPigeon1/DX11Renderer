#include "Component.h"
#include "SceneObject.h"

Transform* Component::GetTransform() { return &m_owner->m_transform; }
