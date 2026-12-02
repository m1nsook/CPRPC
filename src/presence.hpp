#pragma once
#include <cstdint>
#include <optional>
#include <string>

namespace cprpc {
enum class Phase { Unknown, Menu, Loading, Exploring, Driving, Combat, Pursuit, NoPlayer, Mounted, InWorld };
enum class VehicleKind { Unknown, Car, Motorcycle, AirVehicle, Supercar, OffRoad };
struct Snapshot {
    Phase phase = Phase::Unknown;
    std::string district, vehicle, quest, lifePath, radio, track;
    std::optional<int> level, streetCred, heat;
    std::string subdistrict, locale = "en-us";
    VehicleKind vehicleKind = VehicleKind::Unknown;
    bool passengerConfirmed = false;
};
enum class Style { Immersive, Minimal, Detailed };
struct Privacy {
    bool enabled = true, district = true, vehicle = true, quest = false;
    bool progression = true, heat = true, timer = true;
    bool level = true, streetCred = true, lifePath = true, stars = true;
    bool radio = true, track = true;
    bool emojis = true, vehicleCategory = true, subdistrict = true, activity = true;
    std::string language; // Empty = automatic game language.
    Style style = Style::Immersive;
    bool operator==(const Privacy&) const = default;
};
struct Presence {
    std::string details, state;
    std::uint64_t startMs = 0;
    bool operator==(const Presence&) const = default;
};
std::optional<Presence> format(const Snapshot&, const Privacy&, std::uint64_t startMs);
}
