#include "presence.hpp"
#include <string_view>
#include <utility>
namespace cprpc {
namespace {
std::string bounded(std::string text) {
    constexpr std::size_t limit = 128;
    if (text.size() > limit) {
        auto n = limit;
        while (n && (static_cast<unsigned char>(text[n]) & 0xC0) == 0x80) --n;
        text.resize(n);
    }
    return text.size() < 2 ? std::string{} : text;
}
void append(std::string& line, std::string_view item) {
    if (item.empty()) return;
    if (!line.empty()) line += " · ";
    line += item;
}
std::string wanted(int heat, bool stars) {
    if (heat < 1 || heat > 5) return {};
    if (!stars) return "Wanted level " + std::to_string(heat);
    std::string out;
    for (int i = 0; i < 5; ++i) out += i < heat ? "★" : "☆";
    return out;
}
}
std::optional<Presence> format(const Snapshot& s, const Privacy& p, std::uint64_t startMs) {
    if (!p.enabled) return std::nullopt;
    Presence out;
    out.startMs = p.timer ? startMs : 0;
    const bool minimal = p.style == Style::Minimal;
    const bool detailed = p.style == Style::Detailed;
    const auto location = p.district ? s.district : std::string{};
    const auto vehicle = p.vehicle ? s.vehicle : std::string{};
    const auto heat = p.heat && s.heat ? *s.heat : 0;
    const bool traveling = s.phase == Phase::Mounted || s.phase == Phase::Driving;
    const bool pursuit = s.phase == Phase::Pursuit;
    const bool exploring = s.phase == Phase::InWorld || s.phase == Phase::Exploring;
    switch (s.phase) {
    case Phase::NoPlayer: out.details = "In menus or loading"; return out;
    case Phase::Menu: out.details = "Main menu"; return out;
    case Phase::Loading: out.details = "Loading Night City"; return out;
    case Phase::Unknown: out.details = "Playing Cyberpunk 2077"; return out;
    case Phase::Mounted: out.details = "Traveling through " + (location.empty() || minimal ? std::string("Night City") : location); break;
    case Phase::Driving: out.details = "Cruising through " + (location.empty() || minimal ? std::string("Night City") : location); break;
    case Phase::Combat: out.details = "Engaged in combat"; break;
    case Phase::Pursuit: out.details = heat == 5 ? "Surviving MaxTac" : "Wanted by NCPD"; break;
    default: out.details = location.empty() || minimal ? "Exploring Night City" : "Exploring " + location; break;
    }
    if (minimal) {
        if (pursuit) out.state = wanted(heat, p.stars);
    } else {
        if (pursuit) append(out.state, wanted(heat, p.stars));
        if (traveling) append(out.state, vehicle);
        if (!exploring && !traveling) append(out.state, location);
        const bool listening = p.radio && (!s.radio.empty() || (p.track && !s.track.empty()));
        if (!pursuit && s.phase != Phase::Combat && listening) {
            if (!s.radio.empty()) append(out.state, s.radio);
            if (p.track && s.track != s.radio) append(out.state, s.track);
        }
        const bool questShown = p.quest && !s.quest.empty() && (exploring || detailed);
        if (questShown && !pursuit && s.phase != Phase::Combat) append(out.state, s.quest);
        if (p.progression && (detailed || (exploring && !listening && !questShown))) {
            if (p.lifePath) append(out.state, s.lifePath);
            if (p.level && s.level && *s.level > 0) append(out.state, "Level " + std::to_string(*s.level));
            if (detailed && p.streetCred && s.streetCred && *s.streetCred >= 0)
                append(out.state, "Street Cred " + std::to_string(*s.streetCred));
        }

    }
    out.details = bounded(std::move(out.details));
    out.state = bounded(std::move(out.state));
    return out;
}
}
