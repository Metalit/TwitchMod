#include "utils.hpp"

#include "main.hpp"
#include "metacore/shared/maps.hpp"
#include "web-utils/shared/RatelimitedDispatcher.hpp"

using Retry = WebUtils::RatelimitedDispatcher::RetryOptions;

struct CallbackSpriteRequest : WebUtils::GenericRequest<WebUtils::SpriteResponse> {
    CallbackSpriteRequest(std::string url, std::function<void(UnityEngine::Sprite*)> callback = nullptr) : GenericRequest({url}) {
        if (callback)
            callbacks.emplace_back(std::move(callback));
        this->url.noEscape = true;
    }
    std::vector<std::function<void(UnityEngine::Sprite*)>> callbacks;
    int retriesLeft = 2;
};

static UnityEngine::Color const ProperDisabledColor = {0, 0, 0, 0.05};

static WebUtils::RatelimitedDispatcher spriteGetter;
static bool initialized = false;
static std::map<std::string, CallbackSpriteRequest*> awaitingSprites;

static MetaCore::CacheMap<std::string, std::optional<BeatSaver::Models::Beatmap>, 100> cachedMaps;
static std::mutex cachedMapsMutex;
static MetaCore::CacheMap<std::string, UnityEngine::Sprite*, 50> cachedCovers;

static void InitSpriteGetter() {
    if (initialized)
        return;
    initialized = true;
    spriteGetter.maxConcurrentRequests = 4;
    spriteGetter.rateLimitTime = std::chrono::milliseconds(100);
    spriteGetter.onRequestFinished = [](bool success, WebUtils::IRequest* request) -> std::optional<Retry> {
        auto cast = dynamic_cast<CallbackSpriteRequest*>(request);
        auto& url = cast->url;
        auto& response = cast->targetResponse;

        auto sprite = response.responseData.value_or(nullptr).unsafePtr();
        if (!sprite) {
            logger.error("failed to download sprite from {}: {} {}", url.fullURl(), response.httpCode, response.curlStatus);
            if (0 < cast->retriesLeft--)
                return Retry(std::chrono::milliseconds(100));
        }

        MetaCore::Engine::ScheduleMainThread([callbacks = std::move(cast->callbacks), url = url.url, sprite]() {
            for (auto& callback : callbacks)
                callback(sprite);
            awaitingSprites.erase(url);
        });
        return std::nullopt;
    };
}

static void GetSprite(std::string url, std::function<void(UnityEngine::Sprite*)> callback) {
    InitSpriteGetter();
    if (!awaitingSprites.contains(url)) {
        auto request = std::make_unique<CallbackSpriteRequest>(url, callback);
        awaitingSprites[url] = request.get();
        spriteGetter.AddRequest(std::move(request));
        spriteGetter.StartDispatchIfNeeded();
    } else if (callback)
        awaitingSprites[url]->callbacks.emplace_back(std::move(callback));
}

void Utils::GetMap(std::string key, std::function<void(std::optional<BeatSaver::Models::Beatmap>)> callback) {
    logger.debug("requesting map {}", key);
    std::unique_lock lock(cachedMapsMutex);
    if (cachedMaps.contains(key)) {
        if (callback)
            callback(cachedMaps[key]);
        return;
    }
    BeatSaver::API::GetBeatmapByKeyAsync(key, [key, callback = std::move(callback)](std::optional<BeatSaver::API::BeatmapResponse> response) {
        logger.debug("got map response for {}", key);
        if (!response || !response->responseData)
            logger.error("failed to get map: {}", response ? fmt::format("{} {}", response->httpCode, response->curlStatus) : "nullopt");
        std::optional<BeatSaver::Models::Beatmap> result = response ? response->responseData : std::nullopt;
        std::unique_lock lock(cachedMapsMutex);
        cachedMaps[key] = result;
        MetaCore::Engine::ScheduleMainThread([callback = std::move(callback), result = std::move(result)]() {
            if (callback)
                callback(std::move(result));
        });
    });
}

void Utils::GetMaps(std::vector<std::string> keys, std::function<void(std::vector<std::optional<BeatSaver::Models::Beatmap>>)> callback) {
    static std::map<std::string, int> keyToIdx;
    static std::vector<std::string> requestKeys;
    logger.debug("requesting {} maps", keys.size());
    auto unfinished = new std::atomic_int(0);
    auto results = new std::vector<std::optional<BeatSaver::Models::Beatmap>>(keys.size());
    std::unique_lock lock(cachedMapsMutex);
    for (int i = 0; i < keys.size(); i++) {
        auto const& key = keys[i];
        if (!cachedMaps.contains(key)) {
            keyToIdx[key] = i;
            requestKeys.emplace_back(key);
        } else
            (*results)[i] = cachedMaps[key];
        if (requestKeys.size() == 50 || (!requestKeys.empty() && i == keys.size() - 1)) {
            logger.debug("requesting maps {}", requestKeys);
            (*unfinished)++;
            std::map<std::string, int> swap;
            swap.swap(keyToIdx);
            BeatSaver::API::GetBeatmapsByKeysAsync(
                requestKeys, [unfinished, results, keyToIdx = std::move(swap), callback](std::optional<BeatSaver::API::BeatmapMapResponse> response) {
                    logger.debug("got maps response for {}", keyToIdx);
                    if (!response || !response->responseData)
                        logger.error("failed to get maps: {}", response ? fmt::format("{} {}", response->httpCode, response->curlStatus) : "nullopt");
                    else
                        for (auto& [key, map] : *response->responseData) {
                            if (keyToIdx.contains(key))
                                (*results)[keyToIdx.at(key)] = map;
                            else
                                logger.warn("unknown map key returned: {}", key);
                        }
                    std::unique_lock lock(cachedMapsMutex);
                    for (auto& [key, idx] : keyToIdx)
                        cachedMaps[key] = (*results)[idx];
                    if (--(*unfinished) == 0) {
                        logger.debug("got all map responses");
                        MetaCore::Engine::ScheduleMainThread([callback = std::move(callback), results = std::move(*results)]() {
                            if (callback)
                                callback(std::move(results));
                        });
                        delete unfinished;
                        delete results;
                    }
                }
            );
            requestKeys.clear();
        }
    }
    if (*unfinished == 0 && callback) {
        logger.debug("all maps were cached");
        callback(std::move(*results));
        delete unfinished;
        delete results;
    }
}

void Utils::GetCover(BeatSaver::Models::Beatmap const& map, std::function<void(UnityEngine::Sprite*)> callback) {
    auto const& url = map.Versions.front().CoverURL;
    logger.debug("requesting map cover {}: {}", map.Id, url);
    if (cachedCovers.contains(url))
        callback(cachedCovers[url]);
    GetSprite(url, [url, callback = std::move(callback)](UnityEngine::Sprite* sprite) {
        logger.debug("got map cover {}", url);
        cachedCovers[url] = sprite;
        if (callback)
            callback(sprite);
    });
}

void Utils::FixDisabledColor(BSML::SliderSetting* slider) {
    auto colors = slider->slider->colors;
    colors.disabledColor = ProperDisabledColor;
    slider->slider->colors = colors;
}

int Utils::ParseDate(std::string date) {
    std::tm time;
    std::stringstream ss(date);
    ss >> std::get_time(&time, "%Y-%m-%dT%T.");
    int months = time.tm_mon - StartingMonth;
    int years = time.tm_year - StartingYear;
    return months + years * 12;
}
