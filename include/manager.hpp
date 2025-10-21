#pragma once

#include "UnityEngine/Vector3.hpp"
#include "beatsaverplusplus/shared/BeatSaver.hpp"

namespace Manager {
    void Enable();
    void Disable();

    void UpdateChannel();

    void OnChatConnected();
    void OnChatDisconnected();

    void OnChatMessage(std::string const& user, std::string const& message);

    void UpdateScreenConnection();
    void UpdateScreenTransform();
    void OnScreenMoved(UnityEngine::Vector3 const& position, UnityEngine::Vector3 const& rotation);

    void SetIngameOverrideEnabled(bool value);
    void SetIngameOverride(bool value);

    int GetQueueCount();
    std::string GetRequesterAt(int idx);
    BeatSaver::Models::Beatmap const& GetQueueAt(int idx);

    void PlayMap(int idx);
    void SkipMap(int idx);
    void ClearQueue();

    void OnSongsLoaded();
    bool IsDownloading();

    void PresentSettings();
    void PresentQueue();
}
