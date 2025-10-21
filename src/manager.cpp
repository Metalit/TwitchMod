#include "manager.hpp"

#include <regex>

#include "config.hpp"
#include "main.hpp"
#include "metacore/shared/events.hpp"
#include "metacore/shared/game.hpp"
#include "metacore/shared/internals.hpp"
#include "metacore/shared/songs.hpp"
#include "metacore/shared/unity.hpp"
#include "queue.hpp"
#include "screen.hpp"
#include "settings.hpp"
#include "songcore/shared/SongCore.hpp"
#include "songcore/shared/SongLoader/RuntimeSongLoader.hpp"
#include "twitch.hpp"
#include "utils.hpp"

static bool inGame = false;
static bool useOverride = false;
static bool inGameOverride = false;
static std::map<std::string, std::string> userColors;
static std::vector<BeatSaver::Models::Beatmap> queue;
bool downloading = false;
static std::string hashToSelect = "";

static std::string RandomColor() {
    int value = rand() % 0x1000000;
    std::stringstream ss;
    ss << "#" << std::setfill('0') << std::setw(6) << std::hex << value << "ff";
    return ss.str();
}

static void ResolveQueue() {
    auto config = getConfig().Queue.GetValue();
    if (config.size() == queue.size()) {
        bool different = false;
        for (int i = 0; i < queue.size(); i++) {
            if (config[i].Key != queue[i].Id) {
                different = true;
                break;
            }
        }
        if (!different)
            return;
    }
    queue.clear();
    getConfig().Queue.SetValue({});
    std::vector<std::string> keys;
    for (auto& map : config)
        keys.emplace_back(map.Key);
    Utils::GetMaps(keys, [oldConfig = std::move(config)](std::vector<std::optional<BeatSaver::Models::Beatmap>> maps) {
        // update stuff in case more requests have come in between
        // (just add to the end to not mess up indices, it's pretty unlikely anyway)
        auto config = getConfig().Queue.GetValue();
        for (int i = 0; i < maps.size(); i++) {
            if (!maps[i])
                continue;
            queue.emplace_back(std::move(*maps[i]));
            config.emplace_back(oldConfig[i]);
        }
        getConfig().Queue.SetValue(config);
        Queue::SongList::GetInstance()->UpdateUI();
    });
}

void Manager::Enable() {
    ResolveQueue();
    Screen::Enable();
    Screen::SetConnectionIndicator(Twitch::Connected());
    UpdateScreenTransform();
    UpdateChannel();
}

void Manager::Disable() {
    Screen::Disable();
    Twitch::Disconnect();
}

void Manager::UpdateChannel() {
    Twitch::Connect(getConfig().Channel.GetValue());
}

void Manager::OnChatConnected() {
    Screen::SetConnectionIndicator(true);
}

void Manager::OnChatDisconnected() {
    Screen::SetConnectionIndicator(false);
    Screen::Clear();
}

static bool Filter(ConfigUtils::ConfigValue<FilterValue>& min, ConfigUtils::ConfigValue<FilterValue>& max, float value) {
    if (min.GetValue().Enabled) {
        auto minValue = min.GetValue().Value;
        if (value < minValue)
            return false;
    }
    if (max.GetValue().Enabled) {
        auto maxValue = max.GetValue().Value;
        if (value > maxValue)
            return false;
    }
    return true;
}

static bool FilterMap(BeatSaver::Models::Beatmap const& map) {
    if (!getConfig().AllowAI.GetValue() && map.Automapper)
        return false;
    if (!Filter(getConfig().MinLength, getConfig().MaxLength, map.Metadata.Duration))
        return false;
    if (!Filter(getConfig().MinVotes, getConfig().MaxVotes, map.Stats.Score))
        return false;
    if (!Filter(getConfig().MinDate, getConfig().MaxDate, Utils::ParseDate(map.Uploaded)))
        return false;
    auto version = map.Versions.front();
    for (auto& diff : version.Diffs) {
        // check all diffs (in all characteristics) for if any match
        if (!Filter(getConfig().MinNPS, getConfig().MaxNPS, diff.NPS))
            continue;
        if (!Filter(getConfig().MinNJS, getConfig().MaxNJS, diff.NJS))
            continue;
        return true;
    }
    return false;
}

static void HandleBSR(std::string user, std::string key) {
    if (!std::regex_match(key, std::regex("[0-9a-fA-F]+")))
        return;
    Utils::GetMap(key, [user, key](std::optional<BeatSaver::Models::Beatmap> map) {
        if (!map || !FilterMap(*map))
            return;
        queue.emplace_back(*map);
        auto config = getConfig().Queue.GetValue();
        config.emplace_back(user, key);
        getConfig().Queue.SetValue(config);
        Queue::SongList::GetInstance()->UpdateUI();
    });
}

void Manager::OnChatMessage(std::string const& user, std::string const& message) {
    if (!userColors.contains(user))
        userColors[user] = RandomColor();
    if (message.starts_with("!bsr "))
        HandleBSR(user, message.substr(5));
    Screen::PutMessage(fmt::format("<color={}>{}</color>  {}", userColors[user], user, message));
}

static std::tuple<
    ConfigUtils::ConfigValue<UnityEngine::Vector3>&,
    ConfigUtils::ConfigValue<UnityEngine::Vector3>&,
    ConfigUtils::ConfigValue<UnityEngine::Vector2>&>
GetTransformConfig() {
    bool value = useOverride ? inGameOverride : inGame;
    if (value)
        return {getConfig().GamePosition, getConfig().GameRotation, getConfig().GameSize};
    else
        return {getConfig().MenuPosition, getConfig().MenuRotation, getConfig().MenuSize};
}

void Manager::UpdateScreenTransform() {
    auto [pos, rot, size] = GetTransformConfig();
    Screen::SetTransform(pos.GetValue(), rot.GetValue(), size.GetValue());
}

void Manager::OnScreenMoved(UnityEngine::Vector3 const& position, UnityEngine::Vector3 const& rotation) {
    auto [pos, rot, _] = GetTransformConfig();
    pos.SetValue(position);
    rot.SetValue(rotation);
    Settings::ScreenView::GetInstance()->UpdateUI();
}

void Manager::SetIngameOverrideEnabled(bool value) {
    useOverride = value;
    UpdateScreenTransform();
}

void Manager::SetIngameOverride(bool value) {
    inGameOverride = value;
    UpdateScreenTransform();
}

int Manager::GetQueueCount() {
    return queue.size();
}

std::string Manager::GetRequesterAt(int idx) {
    return getConfig().Queue.GetValue()[idx].Requester;
}

BeatSaver::Models::Beatmap const& Manager::GetQueueAt(int idx) {
    return queue[idx];
}

static GlobalNamespace::BeatmapLevel* Find(std::string hash) {
    return MetaCore::Songs::FindLevel(SongCore::SongLoader::RuntimeSongLoader::CUSTOM_LEVEL_PREFIX_ID + hash);
}

static void SetDownloading(bool value) {
    downloading = value;
    Queue::SongDetail::GetInstance()->UpdateUI();
}

static void RemoveFromQueue(int idx) {
    if (idx < 0 || idx > queue.size())
        return;
    queue.erase(queue.begin() + idx);
    auto history = getConfig().History.GetValue();
    auto config = getConfig().Queue.GetValue();
    history.emplace_back(config[idx]);
    if (history.size() > 50)
        history.erase(history.begin());
    config.erase(config.begin() + idx);
    getConfig().History.SetValue(history);
    getConfig().Queue.SetValue(config);
    Queue::SongList::GetInstance()->UpdateUI();
    Queue::QueueFlow::GetInstance()->ShowDetail(false);
}

void Manager::PlayMap(int idx) {
    if (idx < 0 || idx > queue.size())
        return;
    SetDownloading(true);
    auto& map = queue[idx];
    auto hash = map.Versions.front().Hash;
    if (auto level = Find(hash)) {
        hashToSelect = hash;
        RemoveFromQueue(idx);
        OnSongsLoaded();
        return;
    }
    BeatSaver::API::DownloadBeatmapAsync(map, [idx, hash](std::optional<std::filesystem::path> opt) {
        MetaCore::Engine::ScheduleMainThread([idx, hash, valid = opt.has_value()]() {
            RemoveFromQueue(idx);
            if (valid) {
                hashToSelect = hash;
                SongCore::API::Loading::RefreshSongs();
            } else {
                logger.error("failed to download beatmap {}", hash);
                SetDownloading(false);
            }
        });
    });
}

void Manager::SkipMap(int idx) {
    RemoveFromQueue(idx);
}

void Manager::ClearQueue() {
    queue.clear();
    getConfig().Queue.SetValue({});
    Queue::SongList::GetInstance()->UpdateUI();
}

void Manager::OnSongsLoaded() {
    if (hashToSelect.empty())
        return;
    auto level = Find(hashToSelect);
    if (level) {
        auto main = MetaCore::Game::GetMainFlowCoordinator();
        auto pack = main->_beatmapLevelsModel->GetLevelPackForLevelId(level->levelID);
        MetaCore::Songs::SelectLevel(level, pack);
    } else
        logger.error("failed to find downloaded level {}", hashToSelect);
    SetDownloading(false);
    hashToSelect = "";
}

bool Manager::IsDownloading() {
    return downloading;
}

static void Present(HMUI::FlowCoordinator* flowCoordinator) {
    auto main = MetaCore::Game::GetMainFlowCoordinator();
    if (!main->IsFlowCoordinatorInHierarchy(flowCoordinator))
        main->YoungestChildFlowCoordinatorOrSelf()->PresentFlowCoordinator(
            flowCoordinator, nullptr, HMUI::ViewController::AnimationDirection::Horizontal, false, false
        );
    else if (flowCoordinator->childFlowCoordinator)
        flowCoordinator->childFlowCoordinator->DismissChildFlowCoordinatorsRecursively(false);
}

void Manager::PresentSettings() {
    Present(Settings::ModFlow::GetInstance());
}

void Manager::PresentQueue() {
    Present(Queue::QueueFlow::GetInstance());
}

ON_EVENT(MetaCore::Events::GameplaySceneStarted) {
    inGame = true;
    Manager::UpdateScreenTransform();
}

ON_EVENT(MetaCore::Events::GameplaySceneEnded) {
    if (MetaCore::Internals::mapWasRestarted)
        return;
    inGame = false;
    Manager::UpdateScreenTransform();
}
