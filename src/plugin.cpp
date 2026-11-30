#include <RED4ext/RED4ext.hpp>
#define DISCORDPP_IMPLEMENTATION
#include <discordpp.h>
#include "presence.hpp"
#include <chrono>
#include <memory>
#include <string>

namespace {
using Clock = std::chrono::steady_clock;
const RED4ext::v1::Sdk* sdk = nullptr;
RED4ext::v1::PluginHandle handle{};
std::unique_ptr<discordpp::Client> client;
Clock::time_point nextUpdate{};
std::uint64_t startMs = 0;

void log(bool success, const char* message) {
    if (!sdk || !sdk->logger) return;
    if (success && sdk->logger->Info) sdk->logger->Info(handle, message);
    if (!success && sdk->logger->Warn) sdk->logger->Warn(handle, message);
}
void stop() {
    if (client) {
        client->ClearRichPresence();
        discordpp::RunCallbacks();
        client.reset();
    }
}
bool enter(RED4ext::CGameApplication*) {
    try {
        client = std::make_unique<discordpp::Client>();
        client->SetApplicationId(CPRPC_APPLICATION_ID);
        startMs = static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
        nextUpdate = Clock::time_point{};
        log(true,"CPRPC: local Discord client initialized");
    } catch (...) { client.reset(); log(false,"CPRPC: initialization failed"); }
    return true;
}
bool update(RED4ext::CGameApplication*) {
    if (!client) return true;
    try {
        discordpp::RunCallbacks();
        auto now = Clock::now();
        if (now < nextUpdate) return true;
        nextUpdate = now + std::chrono::seconds(60);
        // Running is an engine lifecycle state, not evidence that V is in a save.
        // Never publish guessed district, quest, or player stats.
        const auto presence = cprpc::format({}, {}, startMs);
        discordpp::Activity activity;
        activity.SetType(discordpp::ActivityTypes::Playing);
        if (!presence) {
            client->ClearRichPresence();
            return true;
        }
        activity.SetDetails(presence->details);
        if (!presence->state.empty()) activity.SetState(presence->state);
        if (presence->startMs) {
            discordpp::ActivityTimestamps timestamps;
            timestamps.SetStart(presence->startMs);
            activity.SetTimestamps(timestamps);
        }
#ifdef CPRPC_ENABLE_ARTWORK
        discordpp::ActivityAssets assets;
        assets.SetLargeImage("night_city");
        assets.SetLargeText("Night City");
        assets.SetSmallImage("cprpc");
        assets.SetSmallText("CPRPC");
        activity.SetAssets(assets);
#endif
        discordpp::ActivityButton button;
        button.SetLabel("CPRPC");
        button.SetUrl("https://github.com/m1nsook/CPRPC");
        activity.AddButton(button);
        client->UpdateRichPresence(activity, [](discordpp::ClientResult result) {
            if (result.Successful()) {
                log(true, "CPRPC: presence accepted");
            } else {
                const auto message = "CPRPC: update failed (SDK error type " +
                    std::to_string(static_cast<int>(result.Type())) +
                    "); periodic retry scheduled";
                log(false, message.c_str());
            }
        });
    } catch (...) { log(false,"CPRPC: update failed"); nextUpdate = Clock::now() + std::chrono::seconds(60); }
    return true;
}
bool leave(RED4ext::CGameApplication*) {
    try { stop(); } catch (...) { client.reset(); }
    return true;
}
RED4ext::v1::GameState callbacks{&enter, &update, &leave};
}
RED4EXT_C_EXPORT bool RED4EXT_CALL Main(RED4ext::v1::PluginHandle h,
    RED4ext::v1::EMainReason reason, const RED4ext::v1::Sdk* s) {
    if (reason == RED4ext::v1::EMainReason::Unload) { leave(nullptr); sdk = nullptr; return true; }
    if (reason != RED4ext::v1::EMainReason::Load) return true;
    sdk = s; handle = h;
    if (!sdk || !sdk->gameStates || !sdk->gameStates->Add ||
        !sdk->gameStates->Add(handle, RED4ext::EGameStateType::Running, &callbacks)) {
        log(false,"CPRPC: game lifecycle callback unavailable");
        sdk = nullptr;
        return false;
    }
    log(true,"CPRPC: loaded");
    return true;
}
RED4EXT_C_EXPORT void RED4EXT_CALL Query(RED4ext::v1::PluginInfo* info) {
    info->name = L"CPRPC";
    info->author = L"MISO";
    info->version = RED4EXT_V1_SEMVER(0,1,0);
    info->runtime = RED4EXT_V1_RUNTIME_VERSION_LATEST;
    info->sdk = RED4EXT_V1_SDK_VERSION_CURRENT;
}
RED4EXT_C_EXPORT std::uint32_t RED4EXT_CALL Supports() {
    return RED4EXT_API_VERSION_1;
}
