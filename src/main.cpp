#include "main.hpp"

#include "GlobalNamespace/MainFlowCoordinator.hpp"
#include "bsml/shared/BSML.hpp"
#include "config.hpp"
#include "custom-types/shared/register.hpp"
#include "hooks.hpp"
#include "manager.hpp"
#include "scotland2/shared/modloader.h"
#include "settings.hpp"
#include "songcore/shared/SongCore.hpp"

static modloader::ModInfo modInfo = {MOD_ID, VERSION, 0};

MAKE_AUTO_HOOK_MATCH(
    MainFlowCoordinator_DidActivate,
    &GlobalNamespace::MainFlowCoordinator::DidActivate,
    void,
    GlobalNamespace::MainFlowCoordinator* self,
    bool firstActivation,
    bool addedToHierarchy,
    bool screenSystemEnabling
) {
    MainFlowCoordinator_DidActivate(self, firstActivation, addedToHierarchy, screenSystemEnabling);

    if (getConfig().Enabled.GetValue())
        Manager::Enable();
}

extern "C" void setup(CModInfo* info) {
    *info = modInfo.to_c();

    Paper::Logger::RegisterFileContextId(MOD_ID);

    getConfig().Init(modInfo);
    getConfig().Enabled.AddChangeEvent([](bool enabled) {
        if (enabled)
            Manager::Enable();
        else
            Manager::Disable();
    });
    getConfig().Channel.AddChangeEvent([](auto) { Manager::UpdateChannel(); });

    getConfig().MenuPosition.AddChangeEvent([](auto) { Manager::UpdateScreenTransform(); });
    getConfig().MenuRotation.AddChangeEvent([](auto) { Manager::UpdateScreenTransform(); });
    getConfig().MenuSize.AddChangeEvent([](auto) { Manager::UpdateScreenTransform(); });
    getConfig().GamePosition.AddChangeEvent([](auto) { Manager::UpdateScreenTransform(); });
    getConfig().GameRotation.AddChangeEvent([](auto) { Manager::UpdateScreenTransform(); });
    getConfig().GameSize.AddChangeEvent([](auto) { Manager::UpdateScreenTransform(); });

    logger.info("Completed setup!");
}

extern "C" void late_load() {
    il2cpp_functions::Init();
    custom_types::Register::AutoRegister();
    Hooks::Install();

    SongCore::API::Loading::GetSongsLoadedEvent() += [](auto) {
        Manager::OnSongsLoaded();
    };
    BSML::Register::RegisterMenuButton("Twitch Mod", "Twitch Chat Settings", Manager::PresentSettings);
}
