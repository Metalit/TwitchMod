#pragma once

#include "beatsaber-hook/shared/utils/logging.hpp"

constexpr auto logger = Paper::ConstLoggerContext(MOD_ID);

// first map on BeatSaver: May 2018
constexpr int StartingMonth = 5;
constexpr int StartingYear = 118;

#include "bsml/shared/BSML-Lite/Creation/Layout.hpp"
#include "bsml/shared/Helpers/creation.hpp"
#include "metacore/shared/unity.hpp"

template <class T>
static inline T* LazyCreate(T*& instance, char const* name) {
    if (!instance) {
        if constexpr (std::is_convertible_v<T*, HMUI::ViewController*>)
            instance = BSML::Helpers::CreateViewController<T*>();
        else
            instance = BSML::Helpers::CreateFlowCoordinator<T*>();
        instance->name = name;
        MetaCore::Engine::SetOnDestroy(instance, [&instance]() { instance = nullptr; });
    }
    return instance;
}

static inline UnityEngine::Transform* MakeVertical(BSML::Lite::TransformWrapper parent, float spacing = 1) {
    auto vertical = BSML::Lite::CreateVerticalLayoutGroup(parent);
    vertical->childControlHeight = false;
    vertical->childForceExpandHeight = false;
    vertical->spacing = spacing;
    return vertical->transform;
}
