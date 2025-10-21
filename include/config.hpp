#pragma once

#include "config-utils/shared/config-utils.hpp"

DECLARE_JSON_STRUCT(FilterValue) {
    VALUE_DEFAULT(bool, Enabled, false);
    VALUE_DEFAULT(float, Value, 0);
};

DECLARE_JSON_STRUCT(QueueEntry) {
    VALUE(std::string, Requester);
    VALUE(std::string, Key);

    QueueEntry() = default;
    QueueEntry(std::string requester, std::string key) : Requester(requester), Key(key) {}
};

DECLARE_CONFIG(Config) {
    CONFIG_VALUE(Enabled, bool, "Enable Mod", true);
    CONFIG_VALUE(Channel, std::string, "Twitch Channel", "kmetalit");

    CONFIG_VALUE(MenuPosition, UnityEngine::Vector3, "Menu Position", UnityEngine::Vector3(2, 3.6, 3.5));
    CONFIG_VALUE(MenuRotation, UnityEngine::Vector3, "Menu Rotation", UnityEngine::Vector3(-36, 34, 0));
    CONFIG_VALUE(MenuSize, UnityEngine::Vector2, "Menu Size", UnityEngine::Vector2(58, 72));

    CONFIG_VALUE(GamePosition, UnityEngine::Vector3, "Game Position", UnityEngine::Vector3(0, 4.4, 4));
    CONFIG_VALUE(GameRotation, UnityEngine::Vector3, "Game Rotation", UnityEngine::Vector3(-42, 0, 0));
    CONFIG_VALUE(GameSize, UnityEngine::Vector2, "Game Size", UnityEngine::Vector2(58, 88));

    CONFIG_VALUE(AllowAI, bool, "Allow AI Maps", false);
    CONFIG_VALUE(MinNPS, FilterValue, "Min NPS", {});
    CONFIG_VALUE(MaxNPS, FilterValue, "Max NPS", {});
    CONFIG_VALUE(MinNJS, FilterValue, "Min NJS", {});
    CONFIG_VALUE(MaxNJS, FilterValue, "Max NJS", {});
    CONFIG_VALUE(MinLength, FilterValue, "Min Length", {});
    CONFIG_VALUE(MaxLength, FilterValue, "Max Length", {});
    CONFIG_VALUE(MinVotes, FilterValue, "Min Votes", {});
    CONFIG_VALUE(MaxVotes, FilterValue, "Max Votes", {});
    CONFIG_VALUE(MinDate, FilterValue, "Min Date", {});
    CONFIG_VALUE(MaxDate, FilterValue, "Max Date", {});

    CONFIG_VALUE(Queue, std::vector<QueueEntry>, "Request Queue", {});
    CONFIG_VALUE(History, std::vector<QueueEntry>, "Request History", {});
};
