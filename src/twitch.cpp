#include "twitch.hpp"

#include "irc/client.hpp"
#include "main.hpp"
#include "manager.hpp"
#include "metacore/shared/unity.hpp"

using namespace std::chrono;

static constexpr milliseconds JOIN_RETRY_DELAY = 3000ms;
static constexpr milliseconds CONNECT_RETRY_DELAY = 15000ms;

static std::thread clientThread;
static std::string targetChannel;

static bool stop = false;
static bool running = false;
static bool connected = false;

static void SetConnected(bool value) {
    connected = value;
    MetaCore::Engine::ScheduleMainThread(value ? Manager::OnChatConnected : Manager::OnChatDisconnected);
}

static void OnMessage(IRCMessage ircMessage, TwitchIRCClient* client) {
    std::string user = ircMessage.prefix.nick;
    std::string message = ircMessage.parameters.at(ircMessage.parameters.size() - 1);

    MetaCore::Engine::ScheduleMainThread([user, message]() { Manager::OnChatMessage(user, message); });
}

static void ClientThread() {
    running = true;

    TwitchIRCClient client;
    milliseconds lastJoinTry = 0ms;
    milliseconds lastConnectTry = 0ms;
    std::string channel = targetChannel;

    logger.info("starting client thread");

    client.HookIRCCommand("PRIVMSG", OnMessage);

    while (!stop) {
        auto currentTime = duration_cast<milliseconds>(high_resolution_clock::now().time_since_epoch());
        if (client.Connected()) {
            if (connected && channel != targetChannel) {
                logger.info("changing channel {} -> {}", channel, targetChannel);
                channel = targetChannel;
                SetConnected(false);
            }
            if (!connected && currentTime - lastJoinTry > JOIN_RETRY_DELAY) {
                lastJoinTry = currentTime;
                if (client.JoinChannel(channel)) {
                    logger.info("joined channel {}", channel);
                    SetConnected(true);
                }
            }
        } else {
            connected = false;
            if (currentTime - lastConnectTry > CONNECT_RETRY_DELAY) {
                lastConnectTry = currentTime;
                if (!client.InitSocket() || !client.Connect() || !client.Login("justinfan" + std::to_string(1030307 + rand() % 1030307), "xxx")) {
                    logger.info("failed to connect");
                    client.Disconnect();
                } else
                    logger.info("successfully connected and logged in");
            }
        }
        if (connected)
            client.ReceiveData();
        std::this_thread::yield();
    }

    logger.info("ending client thread");

    client.LeaveChannel();
    client.Disconnect();
    SetConnected(false);

    running = false;
}

void Twitch::Connect(std::string channel) {
    targetChannel = channel;
    if (!running) {
        stop = false;
        clientThread = std::thread(ClientThread);
        clientThread.detach();
    }
}

void Twitch::Disconnect() {
    stop = true;
}

bool Twitch::Connected() {
    return connected;
}
