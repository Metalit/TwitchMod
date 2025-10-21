#pragma once

#include "BSML/shared/BSML/Components/CustomListTableData.hpp"
#include "HMUI/FlowCoordinator.hpp"
#include "HMUI/ViewController.hpp"
#include "UnityEngine/UI/Button.hpp"
#include "custom-types/shared/macros.hpp"

DECLARE_CLASS_CODEGEN(Queue, FilterSettings, HMUI::ViewController) {
    DECLARE_DEFAULT_CTOR();

    DECLARE_OVERRIDE_METHOD_MATCH(void, DidActivate, &HMUI::ViewController::DidActivate, bool firstActivation, bool, bool);

    DECLARE_STATIC_METHOD(FilterSettings*, GetInstance);

   private:
    static FilterSettings* instance;
};

DECLARE_CLASS_CODEGEN(Queue, SongList, HMUI::ViewController) {
    DECLARE_DEFAULT_CTOR();

    DECLARE_OVERRIDE_METHOD_MATCH(void, DidActivate, &HMUI::ViewController::DidActivate, bool firstActivation, bool, bool);
    DECLARE_INSTANCE_METHOD(void, UpdateUI);

    DECLARE_INSTANCE_FIELD(BSML::CustomListTableData*, list);
    DECLARE_INSTANCE_FIELD(UnityEngine::Sprite*, error);
    DECLARE_INSTANCE_FIELD_DEFAULT(int, version, 0);

    DECLARE_STATIC_METHOD(SongList*, GetInstance);

   private:
    static SongList* instance;
};

DECLARE_CLASS_CODEGEN(Queue, SongDetail, HMUI::ViewController) {
    DECLARE_DEFAULT_CTOR();

    DECLARE_OVERRIDE_METHOD_MATCH(void, DidActivate, &HMUI::ViewController::DidActivate, bool firstActivation, bool, bool);
    DECLARE_INSTANCE_METHOD(void, Select, int idx);
    DECLARE_INSTANCE_METHOD(void, UpdateUI);

    DECLARE_INSTANCE_FIELD(HMUI::ImageView*, cover);
    DECLARE_INSTANCE_FIELD(TMPro::TextMeshProUGUI*, title);
    DECLARE_INSTANCE_FIELD(TMPro::TextMeshProUGUI*, author);
    DECLARE_INSTANCE_FIELD(TMPro::TextMeshProUGUI*, webName);
    DECLARE_INSTANCE_FIELD(TMPro::TextMeshProUGUI*, uploader);
    DECLARE_INSTANCE_FIELD(TMPro::TextMeshProUGUI*, votes);
    DECLARE_INSTANCE_FIELD(TMPro::TextMeshProUGUI*, length);
    DECLARE_INSTANCE_FIELD(TMPro::TextMeshProUGUI*, date);
    DECLARE_INSTANCE_FIELD(TMPro::TextMeshProUGUI*, description);
    DECLARE_INSTANCE_FIELD(UnityEngine::UI::Button*, downloadButton);
    DECLARE_INSTANCE_FIELD_DEFAULT(int, selected, -1);
    DECLARE_INSTANCE_FIELD_DEFAULT(int, version, 0);

    DECLARE_STATIC_METHOD(SongDetail*, GetInstance);

   private:
    static SongDetail* instance;
};

DECLARE_CLASS_CODEGEN(Queue, QueueFlow, HMUI::FlowCoordinator) {
    DECLARE_DEFAULT_CTOR();

    DECLARE_OVERRIDE_METHOD_MATCH(void, DidActivate, &HMUI::FlowCoordinator::DidActivate, bool firstActivation, bool, bool);
    DECLARE_OVERRIDE_METHOD_MATCH(void, BackButtonWasPressed, &HMUI::FlowCoordinator::BackButtonWasPressed, HMUI::ViewController*);
    DECLARE_INSTANCE_METHOD(void, ShowDetail, bool shown);

    DECLARE_INSTANCE_FIELD_DEFAULT(bool, detailShown, false);

    DECLARE_STATIC_METHOD(QueueFlow*, GetInstance);

   private:
    static QueueFlow* instance;
};
