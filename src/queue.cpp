#include "queue.hpp"

#include "GlobalNamespace/EulaDisplayViewController.hpp"
#include "HMUI/ScrollView.hpp"
#include "HMUI/VerticalScrollIndicator.hpp"
#include "UnityEngine/UI/ContentSizeFitter.hpp"
#include "assets.hpp"
#include "bsml/shared/BSML.hpp"
#include "config.hpp"
#include "main.hpp"
#include "manager.hpp"
#include "metacore/shared/delegates.hpp"
#include "metacore/shared/game.hpp"
#include "metacore/shared/strings.hpp"
#include "metacore/shared/ui.hpp"
#include "utils.hpp"

DEFINE_TYPE(Queue, FilterSettings);
DEFINE_TYPE(Queue, SongList);
DEFINE_TYPE(Queue, SongDetail);
DEFINE_TYPE(Queue, QueueFlow);

using namespace Queue;

FilterSettings* FilterSettings::instance = nullptr;
SongList* SongList::instance = nullptr;
SongDetail* SongDetail::instance = nullptr;
QueueFlow* QueueFlow::instance = nullptr;

static std::string DecimalFormat(float value) {
    return fmt::format("{:.1f}", value);
}

static std::string PercentFormat(float value) {
    return fmt::format("{}%", (int) (value * 100));
}

static std::string TimeFormat(float value) {
    return MetaCore::Strings::SecondsToString(value);
}

static std::string DateFormat(float value) {
    std::tm time = {.tm_mon = (int) value + StartingMonth, .tm_year = StartingYear};
    std::mktime(&time);
    return fmt::format("{:%B %Y}", time);
}

static int CurrentMaxDate() {
    std::time_t now = std::time(nullptr);
    std::tm* time = std::gmtime(&now);
    int months = time->tm_mon - StartingMonth;
    int years = time->tm_year - StartingYear;
    return months + years * 12;
}

static void AddConfigValueFilter(
    BSML::Lite::TransformWrapper parent,
    ConfigUtils::ConfigValue<FilterValue>& value,
    std::string (*format)(float),
    float increment,
    float min,
    float max
) {
    auto filter = value.GetValue();

    auto horizontal = BSML::Lite::CreateHorizontalLayoutGroup(parent);
    horizontal->childForceExpandWidth = false;
    horizontal->spacing = 2;

    auto slider = BSML::Lite::CreateSliderSetting(horizontal, value.GetName(), increment, filter.Value, min, max, 0, true, {0, 0}, [&value](float v) {
        auto filter = value.GetValue();
        filter.Value = v;
        value.SetValue(filter);
    });
    slider->formatter = format;
    Utils::FixDisabledColor(slider);

    auto toggle = BSML::Lite::CreateToggle(horizontal, value.GetName(), filter.Enabled, [&value, slider](bool enabled) {
        auto filter = value.GetValue();
        filter.Enabled = enabled;
        value.SetValue(filter);
        slider->set_interactable(enabled);
    });

    MetaCore::UI::SetLayoutSize(toggle, 35, 7);
    slider = MetaCore::UI::ReparentSlider(slider, horizontal, 60);
    MetaCore::UI::SetLayoutSize(slider, 60, 7);
}

static UnityEngine::UI::Button* CreateSmallButton(BSML::Lite::TransformWrapper parent, std::string text, std::function<void()> callback) {
    auto button = BSML::Lite::CreateUIButton(parent, text, std::move(callback));
    auto fitter = button->gameObject->AddComponent<UnityEngine::UI::ContentSizeFitter*>();
    fitter->horizontalFit = UnityEngine::UI::ContentSizeFitter::FitMode::PreferredSize;
    fitter->verticalFit = UnityEngine::UI::ContentSizeFitter::FitMode::PreferredSize;
    return button;
}

void FilterSettings::DidActivate(bool firstActivation, bool, bool) {
    if (!firstActivation)
        return;

    auto vertical = MakeVertical(this, 0);

    AddConfigValueToggle(vertical, getConfig().AllowAI);
    AddConfigValueFilter(vertical, getConfig().MinNPS, DecimalFormat, 0.1, 0, 50);
    AddConfigValueFilter(vertical, getConfig().MaxNPS, DecimalFormat, 0.1, 0, 50);
    AddConfigValueFilter(vertical, getConfig().MinNJS, DecimalFormat, 0.1, 0, 50);
    AddConfigValueFilter(vertical, getConfig().MaxNJS, DecimalFormat, 0.1, 0, 50);
    AddConfigValueFilter(vertical, getConfig().MinLength, TimeFormat, 1, 0, 3600);
    AddConfigValueFilter(vertical, getConfig().MaxLength, TimeFormat, 1, 0, 3600);
    AddConfigValueFilter(vertical, getConfig().MinVotes, PercentFormat, 0.01, 0, 1);
    AddConfigValueFilter(vertical, getConfig().MaxVotes, PercentFormat, 0.01, 0, 1);
    AddConfigValueFilter(vertical, getConfig().MinDate, DateFormat, 1, 0, CurrentMaxDate());
    AddConfigValueFilter(vertical, getConfig().MaxDate, DateFormat, 1, 0, CurrentMaxDate());
}

FilterSettings* FilterSettings::GetInstance() {
    return LazyCreate(instance, "TwitchModFilterSettings");
}

void SongList::DidActivate(bool firstActivation, bool, bool) {
    if (!firstActivation) {
        UpdateUI();
        return;
    }

    // create loading spinner since it's not in Lite
    // BSML::parse_and_construct("<loading id='spinner' pref-width='10' pref-height='10' preserve-aspect='true'/>", transform, this);

    list = BSML::Lite::CreateList(this, {-5, 0}, {80, 80}, [this](int idx) {
        SongDetail::GetInstance()->Select(idx);
        QueueFlow::GetInstance()->ShowDetail(true);
    });
    list->set_listStyle(BSML::CustomListTableData::ListStyle::List);
    list->expandCell = true;

    auto scrollView = list->GetComponentInChildren<HMUI::ScrollView*>();
    auto base = FindObjectsOfType<GlobalNamespace::EulaDisplayViewController*>(true)->First()->_textPageScrollView;
    auto instance = Instantiate(base);
    scrollView->_pageUpButton = instance->_pageUpButton;
    scrollView->_pageUpButton->onClick->AddListener(MetaCore::Delegates::MakeUnityAction([scrollView]() { scrollView->PageUpButtonPressed(); }));
    scrollView->_pageDownButton = instance->_pageDownButton;
    scrollView->_pageDownButton->onClick->AddListener(MetaCore::Delegates::MakeUnityAction([scrollView]() { scrollView->PageDownButtonPressed(); }));
    scrollView->_verticalScrollIndicator = instance->_verticalScrollIndicator;
    auto scrollBar = instance->transform->Find("ScrollBar").cast<UnityEngine::RectTransform>();
    scrollBar->SetParent(list->transform, false);
    scrollBar->anchorMin = {1, 0};
    scrollBar->anchorMax = {1, 1};
    scrollBar->offsetMin = {0, 0};
    scrollBar->offsetMax = {8, 0};
    Destroy(instance->gameObject);

    error = PNG_SPRITE(NotFound);

    UpdateUI();
}

void SongList::UpdateUI() {
    if (!_isActivated)
        return;
    list->data->Clear();
    version++;
    for (int i = 0; i < Manager::GetQueueCount(); i++) {
        auto& map = Manager::GetQueueAt(i);
        list->data->Add(BSML::CustomCellInfo::construct(map.Name, map.Uploader.Username));
    }
    list->tableView->ReloadDataKeepingPosition();
    // make sure to get covers after reloading data since they might be cached
    for (int i = 0; i < Manager::GetQueueCount(); i++)
        Utils::GetCover(Manager::GetQueueAt(i), [this, request = version, i](UnityEngine::Sprite* cover) {
            if (request != version)
                return;
            list->data[i]->icon = cover;
            if (list->isActiveAndEnabled)
                list->tableView->RefreshCellsContent();
        });
}

SongList* SongList::GetInstance() {
    return LazyCreate(instance, "TwitchModSongList");
}

static void ManualPosition(UnityEngine::UI::Graphic* graphic, UnityEngine::Vector2 pos, UnityEngine::Vector2 size) {
    auto rect = graphic->rectTransform;
    rect->pivot = {0, 1};
    rect->anchorMin = {0, 1};
    rect->anchorMax = {0, 1};
    rect->anchoredPosition = pos;
    rect->sizeDelta = size;
}

void SongDetail::DidActivate(bool firstActivation, bool, bool) {
    if (!firstActivation) {
        UpdateUI();
        return;
    }

    webName = BSML::Lite::CreateText(this, "");
    webName->overflowMode = TMPro::TextOverflowModes::Ellipsis;
    ManualPosition(webName, {0, 0}, {80, 7});

    uploader = BSML::Lite::CreateText(this, "");
    uploader->overflowMode = TMPro::TextOverflowModes::Ellipsis;
    ManualPosition(uploader, {0, -5}, {80, 7});

    cover = BSML::Lite::CreateImage(this, nullptr);
    cover->material = MetaCore::Game::GetCurvedCornersMaterial();
    ManualPosition(cover, {-1, -11}, {12, 12});

    title = BSML::Lite::CreateText(this, "");
    title->overflowMode = TMPro::TextOverflowModes::Ellipsis;
    ManualPosition(title, {15, -12}, {65, 7});

    author = BSML::Lite::CreateText(this, "");
    author->overflowMode = TMPro::TextOverflowModes::Ellipsis;
    ManualPosition(author, {15, -17}, {65, 7});

    votes = BSML::Lite::CreateText(this, "");
    votes->horizontalAlignment = TMPro::HorizontalAlignmentOptions::Center;
    ManualPosition(votes, {0, -24}, {10, 7});

    length = BSML::Lite::CreateText(this, "");
    length->overflowMode = TMPro::TextOverflowModes::Ellipsis;
    ManualPosition(length, {15, -24}, {45, 7});

    date = BSML::Lite::CreateText(this, "");
    date->horizontalAlignment = TMPro::HorizontalAlignmentOptions::Right;
    ManualPosition(date, {55, -24}, {25, 7});

    description = BSML::Lite::CreateText(this, "");
    description->overflowMode = TMPro::TextOverflowModes::Ellipsis;
    ManualPosition(description, {0, -30}, {80, 32});

    downloadButton = BSML::Lite::CreateUIButton(this, "Play", "ActionButton", {15, -70}, [this]() { Manager::PlayMap(selected); });
    MetaCore::UI::SetLayoutSize(downloadButton, 30, 10);

    auto skipButton = BSML::Lite::CreateUIButton(this, "Skip", {45, -70}, [this]() { Manager::SkipMap(selected); });
    MetaCore::UI::SetLayoutSize(skipButton, 30, 10);

    UpdateUI();
}

void SongDetail::Select(int idx) {
    selected = idx;
    UpdateUI();
}

void SongDetail::UpdateUI() {
    if (!_isActivated)
        return;
    downloadButton->interactable = !Manager::IsDownloading();
    if (selected < 0 || selected >= Manager::GetQueueCount())
        return;
    auto& map = Manager::GetQueueAt(selected);
    version++;
    Utils::GetCover(map, [this, request = version](UnityEngine::Sprite* sprite) {
        if (request != version)
            return;
        cover->sprite = sprite;
    });
    title->text = map.Metadata.SongName;
    author->text = fmt::format("{} [{}]", map.Metadata.SongAuthorName, map.Metadata.LevelAuthorName);
    webName->text = map.Name;
    uploader->text = map.Uploader.Username;
    votes->text = PercentFormat(map.Stats.Score);
    length->text = TimeFormat(map.Metadata.Duration);
    date->text = DateFormat(Utils::ParseDate(map.Uploaded));
    description->text = map.Description;
}

SongDetail* SongDetail::GetInstance() {
    return LazyCreate(instance, "TwitchModSongDetail");
}

void QueueFlow::DidActivate(bool firstActivation, bool, bool) {
    if (!firstActivation)
        return;

    showBackButton = true;
    SetTitle("Request Queue", HMUI::ViewController::AnimationType::In);

    ProvideInitialViewControllers(
        SongList::GetInstance(), FilterSettings::GetInstance(), detailShown ? SongDetail::GetInstance() : nullptr, nullptr, nullptr
    );
}

void QueueFlow::BackButtonWasPressed(HMUI::ViewController*) {
    _parentFlowCoordinator->DismissFlowCoordinator(this, HMUI::ViewController::AnimationDirection::Horizontal, nullptr, false);
}

void QueueFlow::ShowDetail(bool shown) {
    if (shown == detailShown)
        return;
    detailShown = shown;
    if (!_wasActivatedBefore)
        return;
    auto view = shown ? SongDetail::GetInstance() : nullptr;
    SetRightScreenViewController(view, shown ? HMUI::ViewController::AnimationType::In : HMUI::ViewController::AnimationType::Out);
    _providedRightScreenViewController = view;
}

QueueFlow* QueueFlow::GetInstance() {
    return LazyCreate(instance, "TwitchModQueueFlow");
}
