#include "presence.hpp"
#include <string_view>

namespace cprpc {
namespace {
// Bound text conservatively by UTF-8 bytes, never split a codepoint.
std::string bounded(std::string text) {
    constexpr std::size_t limit = 128;
    if (text.size() > limit) {
        auto n = limit;
        while (n && (static_cast<unsigned char>(text[n]) & 0xC0) == 0x80) --n;
        text.resize(n);
    }
    if (text.size() < 2) return {};
    return text;
}
void append(std::string& line, std::string_view item) {
    if (item.empty()) return;
    if (!line.empty()) line += " | ";
    line += item;
}
}
std::optional<Presence> format(const Snapshot& s, const Privacy& p, std::uint64_t startMs) {
    if (!p.enabled) return std::nullopt;
    Presence out;
    out.startMs = p.timer ? startMs : 0;
    switch (s.phase) {
    case Phase::NoPlayer: out.details = "In menus or loading"; break;
    case Phase::Mounted: out.details = p.vehicle && !s.vehicle.empty() ? "Traveling in " + s.vehicle : "Traveling in a vehicle"; break;
    case Phase::InWorld: out.details = "In Night City"; break;
    case Phase::Menu: out.details = "Main menu"; break;
    case Phase::Loading: out.details = "Loading Night City"; break;
    case Phase::Exploring: out.details = "Exploring Night City"; break;
    case Phase::Driving: out.details = p.vehicle && !s.vehicle.empty() ? "Driving " + s.vehicle : "Driving through Night City"; break;
    case Phase::Combat: out.details = "In combat"; break;
    case Phase::Pursuit:
        out.details = "Evading NCPD";
        if (p.heat && s.heat && *s.heat == 5) out.details = "Evading MaxTac";
        if (p.heat && s.heat && *s.heat >= 1 && *s.heat <= 5) out.details += " - Heat " + std::to_string(*s.heat);
        break;
    default: out.details = "Playing Cyberpunk 2077"; break;
    }
    // Never carry gameplay fields into menus, loading, or unknown states.
    if (s.phase == Phase::Menu || s.phase == Phase::Loading || s.phase == Phase::Unknown || s.phase == Phase::NoPlayer) return out;
    if (p.district) append(out.state, s.district);
    if (p.progression && s.level && *s.level > 0) append(out.state, "Level " + std::to_string(*s.level));
    if (p.progression && s.streetCred && *s.streetCred >= 0) append(out.state, "Street Cred " + std::to_string(*s.streetCred));
    if (p.progression) append(out.state, s.lifePath);
    if (p.quest) append(out.state, s.quest);
    out.details = bounded(std::move(out.details));
    out.state = bounded(std::move(out.state));
    return out;
}
}
