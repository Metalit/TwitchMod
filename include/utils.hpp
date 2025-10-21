#pragma once

#include "UnityEngine/Sprite.hpp"
#include "beatsaverplusplus/shared/BeatSaver.hpp"
#include "bsml/shared/BSML/Components/Settings/SliderSetting.hpp"

namespace Utils {
    void GetMap(std::string key, std::function<void(std::optional<BeatSaver::Models::Beatmap>)> callback);
    void GetMaps(std::vector<std::string> keys, std::function<void(std::vector<std::optional<BeatSaver::Models::Beatmap>>)> callback);
    void GetCover(BeatSaver::Models::Beatmap const& map, std::function<void(UnityEngine::Sprite*)> callback);

    void FixDisabledColor(BSML::SliderSetting* slider);

    int ParseDate(std::string date);
}
