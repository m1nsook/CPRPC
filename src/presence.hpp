#pragma once
#include <cstdint>
#include <optional>
#include <string>

namespace cprpc {
enum class Phase { Unknown, Menu, Loading, Exploring, Driving, Combat, Pursuit, NoPlayer, Mounted, InWorld };
struct Snapshot {
    Phase phase = Phase::Unknown;
    std::string district, vehicle, quest, lifePath;
    std::optional<int> level, streetCred, heat;
};
struct Privacy {
    bool enabled = true, district = true, vehicle = true, quest = false;
    bool progression = true, heat = true, timer = true;
};
struct Presence {
    std::string details, state;
    std::uint64_t startMs = 0;
    bool operator==(const Presence&) const = default;
};
std::optional<Presence> format(const Snapshot&, const Privacy&, std::uint64_t startMs);
}
