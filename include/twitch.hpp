#pragma once

#include <functional>
#include <string>

namespace Twitch {
    void Connect(std::string channel);
    void Disconnect();

    bool Connected();
}
