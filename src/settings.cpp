#include "settings.hpp"

#include "config.hpp"
#include "main.hpp"
#include "manager.hpp"
#include "metacore/shared/ui.hpp"

DEFINE_TYPE(Settings, MainView);
DEFINE_TYPE(Settings, ScreenView);
DEFINE_TYPE(Settings, ModFlow);

using namespace Settings;

MainView* MainView::instance = nullptr;
ScreenView* ScreenView::instance = nullptr;
ModFlow* ModFlow::instance = nullptr;

void MainView::DidActivate(bool firstActivation, bool, bool) {
    if (!firstActivation)
        return;
    auto vertical = MakeVertical(this);

    AddConfigValueToggle(vertical, getConfig().Enabled);

    AddConfigValueInputString(vertical, getConfig().Channel);

    BSML::Lite::CreateUIButton(vertical, "Open Queue", Manager::PresentQueue);
}

MainView* MainView::GetInstance() {
    return LazyCreate(instance, "TwitchModMainSettings");
}

void ScreenView::DidActivate(bool firstActivation, bool, bool) {
    Manager::SetIngameOverrideEnabled(true);

    if (!firstActivation) {
        UpdateUI();
        return;
    }

    auto parent = MakeVertical(this);

    rectTransform->sizeDelta = {0, 16};
    MetaCore::UI::CreateTextSegmentedControl(parent, {"Menu", "Ingame"}, [this](int selected) {
        menuParent->SetActive(selected == 0);
        gameParent->SetActive(selected == 1);
        Manager::SetIngameOverride(selected == 1);
    });

    menuParent = MakeVertical(parent)->gameObject;
    gameParent = MakeVertical(parent)->gameObject;

    auto menuPos = AddConfigValueIncrementVector3(menuParent, getConfig().MenuPosition, 2, 0.01);
    for (auto setting : menuPos)
        MetaCore::UI::AddIncrementIncrement(setting, 0.1);
    menuPosX = menuPos[0];
    menuPosY = menuPos[1];
    menuPosZ = menuPos[2];

    auto menuRot = AddConfigValueIncrementVector3(menuParent, getConfig().MenuRotation, 0, 1);
    for (auto setting : menuRot)
        MetaCore::UI::AddIncrementIncrement(setting, 10);
    menuRotX = menuRot[0];
    menuRotY = menuRot[1];
    menuRotZ = menuRot[2];

    auto menuScale = AddConfigValueIncrementVector2(menuParent, getConfig().MenuSize, 0, 1);
    for (auto setting : menuScale)
        MetaCore::UI::AddIncrementIncrement(setting, 10);
    menuScaleX = menuScale[0];
    menuScaleY = menuScale[1];

    auto gamePos = AddConfigValueIncrementVector3(gameParent, getConfig().GamePosition, 2, 0.01);
    for (auto setting : gamePos)
        MetaCore::UI::AddIncrementIncrement(setting, 0.1);
    gamePosX = gamePos[0];
    gamePosY = gamePos[1];
    gamePosZ = gamePos[2];

    auto gameRot = AddConfigValueIncrementVector3(gameParent, getConfig().GameRotation, 0, 1);
    for (auto setting : gameRot)
        MetaCore::UI::AddIncrementIncrement(setting, 10);
    gameRotX = gameRot[0];
    gameRotY = gameRot[1];
    gameRotZ = gameRot[2];

    auto gameScale = AddConfigValueIncrementVector2(gameParent, getConfig().GameSize, 0, 1);
    for (auto setting : gameScale)
        MetaCore::UI::AddIncrementIncrement(setting, 10);
    gameScaleX = gameScale[0];
    gameScaleY = gameScale[1];

    gameParent->active = false;
    Manager::SetIngameOverride(false);
}

void ScreenView::DidDeactivate(bool, bool) {
    Manager::SetIngameOverrideEnabled(false);
}

void ScreenView::UpdateUI() {
    if (!_isActivated)
        return;

    auto menuPos = getConfig().MenuPosition.GetValue();
    menuPosX->set_Value(menuPos.x);
    menuPosY->set_Value(menuPos.y);
    menuPosZ->set_Value(menuPos.z);

    auto menuRot = getConfig().MenuRotation.GetValue();
    menuRotX->set_Value(menuRot.x);
    menuRotY->set_Value(menuRot.y);
    menuRotZ->set_Value(menuRot.z);

    auto menuScale = getConfig().MenuSize.GetValue();
    menuScaleX->set_Value(menuScale.x);
    menuScaleY->set_Value(menuScale.y);

    auto gamePos = getConfig().GamePosition.GetValue();
    gamePosX->set_Value(gamePos.x);
    gamePosY->set_Value(gamePos.y);
    gamePosZ->set_Value(gamePos.z);

    auto gameRot = getConfig().GameRotation.GetValue();
    gameRotX->set_Value(gameRot.x);
    gameRotY->set_Value(gameRot.y);
    gameRotZ->set_Value(gameRot.z);

    auto gameScale = getConfig().GameSize.GetValue();
    gameScaleX->set_Value(gameScale.x);
    gameScaleY->set_Value(gameScale.y);
}

ScreenView* ScreenView::GetInstance() {
    return LazyCreate(instance, "TwitchModScreenSettings");
}

void ModFlow::DidActivate(bool firstActivation, bool, bool) {
    if (!firstActivation)
        return;

    showBackButton = true;
    SetTitle("Twitch Settings", HMUI::ViewController::AnimationType::In);

    ProvideInitialViewControllers(MainView::GetInstance(), nullptr, ScreenView::GetInstance(), nullptr, nullptr);
}

void ModFlow::BackButtonWasPressed(HMUI::ViewController*) {
    _parentFlowCoordinator->DismissFlowCoordinator(this, HMUI::ViewController::AnimationDirection::Horizontal, nullptr, false);
}

ModFlow* ModFlow::GetInstance() {
    return LazyCreate(instance, "TwitchModSettingsFlow");
}
