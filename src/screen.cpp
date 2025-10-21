#include "screen.hpp"

#include "UnityEngine/RectOffset.hpp"
#include "UnityEngine/UI/ContentSizeFitter.hpp"
#include "assets.hpp"
#include "bsml/shared/BSML-Lite.hpp"
#include "bsml/shared/BSML/Components/Backgroundable.hpp"
#include "bsml/shared/Helpers/utilities.hpp"
#include "config.hpp"
#include "main.hpp"
#include "manager.hpp"
#include "metacore/shared/ui.hpp"

static bool initialized = false;
static BSML::FloatingScreen* screen;
static UnityEngine::UI::VerticalLayoutGroup* layout;
static HMUI::ImageView* indicator;
static TMPro::TextMeshProUGUI* indicatorText;

static void OnHandleReleased(BSML::FloatingScreen*, BSML::FloatingScreenHandleEventArgs const& event) {
    auto rot = event.rotation;
    Manager::OnScreenMoved(event.position, rot.eulerAngles);
}

static void Init() {
    if (initialized)
        return;
    initialized = true;
    screen = BSML::Lite::CreateFloatingScreen({1, 1}, {0, 0, 0}, {0, 0, 0}, 0, false, true, BSML::Side::Bottom);
    screen->name = "TwitchModChatScreen";
    UnityEngine::Object::Destroy(screen->GetComponent<UnityEngine::UI::RectMask2D*>());

    auto bg = UnityEngine::GameObject::New_ctor("BG");
    bg->AddComponent<BSML::Backgroundable*>()->ApplyBackground("round-rect-panel");
    auto rect = bg->GetComponent<UnityEngine::RectTransform*>();
    rect->SetParent(screen->transform, false);
    rect->anchorMin = {0, 0};
    rect->anchorMax = {1, 1};
    rect->offsetMin = {0, 0};
    rect->offsetMax = {0, 0};

    auto container = UnityEngine::GameObject::New_ctor("Container");
    container->AddComponent<UnityEngine::UI::RectMask2D*>();
    rect = container->GetComponent<UnityEngine::RectTransform*>();
    rect->SetParent(screen->transform, false);
    rect->anchorMin = {0, 0};
    rect->anchorMax = {1, 1};
    rect->offsetMin = {0, 0};
    rect->offsetMax = {0, 0};

    layout = BSML::Lite::CreateVerticalLayoutGroup(container);
    layout->GetComponent<UnityEngine::UI::ContentSizeFitter*>()->verticalFit = UnityEngine::UI::ContentSizeFitter::FitMode::PreferredSize;
    layout->padding = UnityEngine::RectOffset::New_ctor(1, 1, 1, 1);
    layout->childForceExpandWidth = true;
    layout->childForceExpandHeight = false;
    layout->childControlHeight = true;
    layout->childAlignment = UnityEngine::TextAnchor::LowerLeft;
    layout->rectTransform->pivot = {0, 0};

    indicator = BSML::Lite::CreateImage(screen, BSML::Utilities::FindSpriteCached("SmallFullCircle"), {3, -4}, {3, 3});
    rect = indicator->rectTransform;
    rect->anchorMin = {0, 0};
    rect->anchorMax = {0, 0};

    indicatorText = BSML::Lite::CreateText(screen, "", {6, -1.5}, {20, 10});
    rect = indicatorText->rectTransform;
    rect->anchorMin = {0, 0};
    rect->anchorMax = {0, 0};
    rect->pivot = {0, 1};

    rect = BSML::Lite::CreateClickableImage(screen, PNG_SPRITE(Queue), Manager::PresentQueue, {-8, -4.5}, {4, 4})->rectTransform;
    rect->anchorMin = {1, 0};
    rect->anchorMax = {1, 0};

    rect = BSML::Lite::CreateClickableImage(screen, PNG_SPRITE(Settings), Manager::PresentSettings, {-4, -4.5}, {3, 3})->rectTransform;
    rect->anchorMin = {1, 0};
    rect->anchorMax = {1, 0};

    UnityEngine::Object::DontDestroyOnLoad(screen);
    screen->HandleReleased += OnHandleReleased;
}

void Screen::Enable() {
    Init();
    screen->gameObject->active = true;
}

void Screen::Disable() {
    if (!initialized)
        return;
    screen->gameObject->active = false;
}

void Screen::SetTransform(UnityEngine::Vector3 const& position, UnityEngine::Vector3 const& rotation, UnityEngine::Vector2 const& size) {
    if (!initialized)
        return;
    screen->transform->SetPositionAndRotation(position, UnityEngine::Quaternion::Euler(rotation));
    screen->set_ScreenSize(size);
    auto scale = screen->handle->transform->localScale;
    screen->handle->transform->localScale = {scale.x, 1.5, 1.5};
    MetaCore::UI::SetLayoutSize(layout, size.x, -1);
}

void Screen::PutMessage(std::string message) {
    if (!initialized)
        return;
    auto text = BSML::Lite::CreateText(layout, message);
    text->transform->SetAsLastSibling();
    text->enableWordWrapping = true;
    text->fontSize = 3.2;
    text->alignment = TMPro::TextAlignmentOptions::MidlineLeft;

    auto height = screen->get_rectTransform()->rect.height;
    for (auto child : layout->GetComponentsInChildren<TMPro::TextMeshProUGUI*>()) {
        auto rect = child->rectTransform;
        // I think this is a little off but it's good enough
        if (rect->localPosition.y - rect->rect.yMax > height)
            UnityEngine::Object::Destroy(child->gameObject);
    }
}

void Screen::Clear() {
    if (!initialized)
        return;
    for (auto child : layout->GetComponentsInChildren<TMPro::TextMeshProUGUI*>())
        UnityEngine::Object::Destroy(child->gameObject);
}

void Screen::SetConnectionIndicator(bool connected) {
    if (!initialized)
        return;
    indicator->color = connected ? UnityEngine::Color::get_green() : UnityEngine::Color::get_red();
    indicatorText->text = connected ? "Connected" : "Not Connected";
}
