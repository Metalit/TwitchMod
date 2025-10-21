#pragma once

#include "UnityEngine/Vector2.hpp"
#include "UnityEngine/Vector3.hpp"

namespace Screen {
    void Enable();
    void Disable();

    void SetTransform(UnityEngine::Vector3 const& position, UnityEngine::Vector3 const& rotation, UnityEngine::Vector2 const& size);

    void PutMessage(std::string text);
    void Clear();

    void SetConnectionIndicator(bool connected);
}
