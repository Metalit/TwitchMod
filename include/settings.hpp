#pragma once

#include "HMUI/FlowCoordinator.hpp"
#include "HMUI/ViewController.hpp"
#include "bsml/shared/BSML/Components/Settings/IncrementSetting.hpp"
#include "custom-types/shared/macros.hpp"

DECLARE_CLASS_CODEGEN(Settings, MainView, HMUI::ViewController) {
    DECLARE_DEFAULT_CTOR();

    DECLARE_OVERRIDE_METHOD_MATCH(void, DidActivate, &HMUI::ViewController::DidActivate, bool firstActivation, bool, bool);

    DECLARE_STATIC_METHOD(MainView*, GetInstance);

   private:
    static MainView* instance;
};

DECLARE_CLASS_CODEGEN(Settings, ScreenView, HMUI::ViewController) {
    DECLARE_DEFAULT_CTOR();

    DECLARE_OVERRIDE_METHOD_MATCH(void, DidActivate, &HMUI::ViewController::DidActivate, bool firstActivation, bool, bool);
    DECLARE_OVERRIDE_METHOD_MATCH(void, DidDeactivate, &HMUI::ViewController::DidDeactivate, bool, bool);
    DECLARE_INSTANCE_METHOD(void, UpdateUI);

    DECLARE_INSTANCE_FIELD(UnityEngine::GameObject*, menuParent);
    DECLARE_INSTANCE_FIELD(BSML::IncrementSetting*, menuPosX);
    DECLARE_INSTANCE_FIELD(BSML::IncrementSetting*, menuPosY);
    DECLARE_INSTANCE_FIELD(BSML::IncrementSetting*, menuPosZ);
    DECLARE_INSTANCE_FIELD(BSML::IncrementSetting*, menuRotX);
    DECLARE_INSTANCE_FIELD(BSML::IncrementSetting*, menuRotY);
    DECLARE_INSTANCE_FIELD(BSML::IncrementSetting*, menuRotZ);
    DECLARE_INSTANCE_FIELD(BSML::IncrementSetting*, menuScaleX);
    DECLARE_INSTANCE_FIELD(BSML::IncrementSetting*, menuScaleY);
    DECLARE_INSTANCE_FIELD(UnityEngine::GameObject*, gameParent);
    DECLARE_INSTANCE_FIELD(BSML::IncrementSetting*, gamePosX);
    DECLARE_INSTANCE_FIELD(BSML::IncrementSetting*, gamePosY);
    DECLARE_INSTANCE_FIELD(BSML::IncrementSetting*, gamePosZ);
    DECLARE_INSTANCE_FIELD(BSML::IncrementSetting*, gameRotX);
    DECLARE_INSTANCE_FIELD(BSML::IncrementSetting*, gameRotY);
    DECLARE_INSTANCE_FIELD(BSML::IncrementSetting*, gameRotZ);
    DECLARE_INSTANCE_FIELD(BSML::IncrementSetting*, gameScaleX);
    DECLARE_INSTANCE_FIELD(BSML::IncrementSetting*, gameScaleY);

    DECLARE_STATIC_METHOD(ScreenView*, GetInstance);

   private:
    static ScreenView* instance;
};

DECLARE_CLASS_CODEGEN(Settings, ModFlow, HMUI::FlowCoordinator) {
    DECLARE_DEFAULT_CTOR();

    DECLARE_OVERRIDE_METHOD_MATCH(void, DidActivate, &HMUI::FlowCoordinator::DidActivate, bool firstActivation, bool, bool);
    DECLARE_OVERRIDE_METHOD_MATCH(void, BackButtonWasPressed, &HMUI::FlowCoordinator::BackButtonWasPressed, HMUI::ViewController*);

    DECLARE_STATIC_METHOD(ModFlow*, GetInstance);

   private:
    static ModFlow* instance;
};
