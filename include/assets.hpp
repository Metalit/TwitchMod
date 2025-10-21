#pragma once

#include "metacore/shared/assets.hpp"

#define DECLARE_ASSET(name, binary)       \
    const IncludedAsset name {            \
        Externs::_binary_##binary##_start, \
        Externs::_binary_##binary##_end    \
    };

#define DECLARE_ASSET_NS(namespaze, name, binary) \
    namespace namespaze { DECLARE_ASSET(name, binary) }

namespace IncludedAssets {
    namespace Externs {
        extern "C" uint8_t _binary_NotFound_png_start[];
        extern "C" uint8_t _binary_NotFound_png_end[];
        extern "C" uint8_t _binary_Queue_png_start[];
        extern "C" uint8_t _binary_Queue_png_end[];
        extern "C" uint8_t _binary_Settings_png_start[];
        extern "C" uint8_t _binary_Settings_png_end[];
    }

    // NotFound.png
    DECLARE_ASSET(NotFound_png, NotFound_png);
    // Queue.png
    DECLARE_ASSET(Queue_png, Queue_png);
    // Settings.png
    DECLARE_ASSET(Settings_png, Settings_png);
}
