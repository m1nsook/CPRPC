#include <RED4ext/RED4ext.hpp>
#define DISCORDPP_IMPLEMENTATION
#include <discordpp.h>
#include "presence.hpp"
#include "game_state.hpp"
#include "arc_settings.hpp"
#include <chrono>
#include <memory>
#include <string>

namespace {
using Clock = std::chrono::steady_clock;
const RED4ext::v1::Sdk* sdk = nullptr;
RED4ext::v1::PluginHandle handle{};
std::unique_ptr<discordpp::Client> client;
Clock::time_point nextUpdate{}, nextPublish{}, refreshAt{}, heartbeatAt{};
std::uint64_t sampleCount = 0;
std::optional<cprpc::Presence> lastSent;
std::string lastDiagnostic, arcStatus;
std::optional<cprpc::Privacy> lastPrivacy;
unsigned generation = 0;
unsigned requestNumber = 0;
std::uint64_t startMs = 0;

void log(bool success, const char* message) {
    if (!sdk || !sdk->logger) return;
    if (success && sdk->logger->Info) sdk->logger->Info(handle, message);
    if (!success && sdk->logger->Warn) sdk->logger->Warn(handle, message);
}
void stop() {
    ++generation;
    lastSent.reset();
    lastDiagnostic.clear();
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
        nextUpdate = nextPublish = refreshAt = heartbeatAt = Clock::time_point{};
        sampleCount = 0;
        requestNumber = 0;
        lastSent.reset();
        lastDiagnostic.clear();
        lastPrivacy.reset();
        arcStatus.clear();
        ++generation;
        log(true, ("CPRPC: local Discord client initialized; application_id=" + std::to_string(CPRPC_APPLICATION_ID)).c_str());
    } catch (...) { client.reset(); log(false,"CPRPC: initialization failed"); }
    return true;
}
bool update(RED4ext::CGameApplication*) {
    // RED4ext 1.31.1 StateSystem::Run erases a callback returning true.
    // RunningState ignores the aggregate result, so false keeps polling alive.
    if (!client) return false;
    try {
        discordpp::RunCallbacks();
        auto now = Clock::now();
        if (now < nextUpdate) return false;
        nextUpdate = now + std::chrono::seconds(2);
        ++sampleCount;
        if (now >= heartbeatAt) {
            heartbeatAt = now + std::chrono::seconds(30);
            log(true, ("CPRPC: heartbeat; samples=" + std::to_string(sampleCount) +
                "; requests=" + std::to_string(requestNumber)).c_str());
        }
        auto arc = cprpc::readArcSettings();
        // Never silently re-enable sharing if the optional framework temporarily loses its settings.
        if (arc.status != "M1 Arc 1.1.0" && lastPrivacy) arc.privacy = *lastPrivacy;
        if (arc.status != arcStatus) {
            arcStatus = arc.status;
            log(true, ("CPRPC: settings source: " + arcStatus).c_str());
            if (arcStatus == "M1 Arc 1.1.0")
                cprpc::arcLog("INFO", "CPRPC connected to M1 Arc 1.1.0");
        }
        const bool changed = !lastPrivacy || *lastPrivacy != arc.privacy;
        lastPrivacy = arc.privacy;
        if (changed) {
            log(true, (std::string("CPRPC: settings applied; quest=") + (arc.privacy.quest ? "on" : "off") +
                "; district=" + (arc.privacy.district ? "on" : "off")).c_str());
        }
        if (!arc.privacy.enabled) {
            if (changed || lastSent) {
                ++generation;
                client->ClearRichPresence();
                lastSent.reset();
                refreshAt = Clock::time_point{};
                log(true, "CPRPC: disabled; presence cleared");
                if (arcStatus == "M1 Arc 1.1.0") cprpc::arcLog("INFO", "Rich Presence disabled");
            }
            return false;
        }
        const auto sample = cprpc::readGame();
        if (sample.diagnostic != lastDiagnostic) {
            lastDiagnostic = sample.diagnostic;
            log(true, ("CPRPC: state probe: " + lastDiagnostic).c_str());
        }
        const auto presence = cprpc::format(sample.snapshot, arc.privacy, startMs);
        if (changed) refreshAt = Clock::time_point{};
        if (now < nextPublish || (lastSent == presence && now < refreshAt)) return false;
        nextPublish = now + std::chrono::seconds(15);
        refreshAt = now + std::chrono::seconds(60);
        lastSent = presence;
        discordpp::Activity activity;
        activity.SetType(discordpp::ActivityTypes::Playing);
        if (!presence) {
            client->ClearRichPresence();
            return false;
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
        if (arc.privacy.projectLink) {
            discordpp::ActivityButton button;
            button.SetLabel("Get CPRPC");
            button.SetUrl("https://www.nexusmods.com/cyberpunk2077/mods/40154");
            activity.AddButton(button);
        }
        const auto requestGeneration = generation;
        const auto request = ++requestNumber;
        const auto sentAt = Clock::now();
        log(true, ("CPRPC: submitting presence #" + std::to_string(request) + " details=" + presence->details + " state=" + presence->state).c_str());
        client->UpdateRichPresence(activity, [requestGeneration, request, sentAt](discordpp::ClientResult result) {
            if (generation != requestGeneration) return;
            if (result.Successful()) {
                const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - sentAt).count();
                log(true, ("CPRPC: presence accepted #" + std::to_string(request) + " after " + std::to_string(elapsed) + "ms").c_str());
            } else {
                const auto message = "CPRPC: update failed #" + std::to_string(request) + " (SDK error type " +
                    std::to_string(static_cast<int>(result.Type())) +
                    "); periodic retry scheduled";
                log(false, message.c_str());
                // Callback is pumped on the game thread; mirror failures only.
                if (arcStatus == "M1 Arc 1.1.0") cprpc::arcLog("WARNING", message.c_str());
                // Keep the 15-second send floor; permit retry on the next sample.
                refreshAt = Clock::time_point{};
            }
        });
    } catch (...) { log(false,"CPRPC: update failed"); nextUpdate = Clock::now() + std::chrono::seconds(15); refreshAt = Clock::time_point{}; }
    return false;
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
    info->version = RED4EXT_V1_SEMVER(0,5,2);
    info->runtime = RED4EXT_V1_RUNTIME_VERSION_LATEST;
    info->sdk = RED4EXT_V1_SDK_VERSION_CURRENT;
}
RED4EXT_C_EXPORT std::uint32_t RED4EXT_CALL Supports() {
    return RED4EXT_API_VERSION_1;
}
