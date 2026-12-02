#include "presence.hpp"
#include "locale.hpp"
#include <string_view>
#include <utility>
namespace cprpc {
namespace {
constexpr std::size_t limit = 128;
std::string bounded(std::string text) {
    if (text.size() > limit) {
        auto n = limit;
        while (n && (static_cast<unsigned char>(text[n]) & 0xC0) == 0x80) --n;
        text.resize(n);
    }
    return text.size() < 2 ? std::string{} : text;
}
// Fit complete segments first; only truncate a single overlong primary segment.
void append(std::string& line, std::string_view item) {
    if (item.empty()) return;
    if (line.empty()) { line = bounded(std::string(item)); return; }
    constexpr std::string_view separator = " · ";
    if (line.size() + separator.size() + item.size() <= limit) {
        line += separator; line += item;
    }
}
std::string tagged(std::string_view emoji, std::string_view value) {
    if (value.empty()) return {};
    return std::string(emoji) + " " + std::string(value);
}
std::string_view vehicleIcon(VehicleKind kind) {
    switch (kind) {
    case VehicleKind::Motorcycle: return "🏍️";
    case VehicleKind::Supercar: return "🏎️";
    case VehicleKind::OffRoad: return "🚙";
    case VehicleKind::AirVehicle: return "🚁";
    default: return "🚗";
    }
}
std::string wanted(int heat, bool stars, std::string_view label) {
    if (heat < 1 || heat > 5) return {};
    if (!stars) return std::string(label) + " " + std::to_string(heat);
    std::string out;
    for (int i = 0; i < 5; ++i) out += i < heat ? "★" : "☆";
    return out;
}
}
std::optional<Presence> format(const Snapshot& s, const Privacy& p, std::uint64_t startMs) {
    if (!p.enabled) return std::nullopt;
    Presence out;
    out.startMs = p.timer ? startMs : 0;
    auto t = [&](Label label) { return localized(s.locale, label); };
    const bool minimal = p.style == Style::Minimal;
    const bool detailed = p.style == Style::Detailed;
    const bool traveling = s.phase == Phase::Mounted || s.phase == Phase::Driving;
    const bool pursuit = s.phase == Phase::Pursuit;
    const bool exploring = s.phase == Phase::InWorld || s.phase == Phase::Exploring;
    const auto heat = p.heat && s.heat ? *s.heat : 0;
    const auto location = p.district && !minimal ? s.district : std::string{};
    const auto subdistrict = p.district && !minimal && s.subdistrict != location ? s.subdistrict : std::string{};
    switch (s.phase) {
    case Phase::NoPlayer: out.details = tagged("🎮", t(Label::NoPlayer)); return out;
    case Phase::Menu: out.details = tagged("🎮", t(Label::Menu)); return out;
    case Phase::Loading: out.details = tagged("⏳", t(Label::Loading)); return out;
    case Phase::Unknown: out.details = tagged("🎮", t(Label::Playing)); return out;
    case Phase::Mounted: out.details = tagged(s.passengerConfirmed ? "🚕" : "🚘", t(s.passengerConfirmed ? Label::Passenger : Label::Traveling)); break;
    case Phase::Driving: out.details = tagged(p.vehicle && !minimal ? vehicleIcon(s.vehicleKind) : "🚘", t(Label::Driving)); break;
    case Phase::Combat: out.details = tagged("🔫", t(Label::Conflict)); break;
    case Phase::Pursuit: out.details = tagged(heat == 5 ? "⚠️" : "🚨", t(heat == 5 ? Label::MaxTac : Label::Pursuit)); break;
    default: out.details = location.empty() && subdistrict.empty() ? tagged("🚶", t(Label::Exploring)) : std::string{}; break;
    }
    if (exploring && location.empty() && subdistrict.empty()) append(out.details, tagged("🌃", t(Label::NightCity)));
    if (pursuit) append(out.details, wanted(heat, p.stars, t(Label::Wanted)));
    if (!minimal) {
        append(out.details, tagged("🗺️", location));
        append(out.details, tagged("📍", subdistrict));
        if (traveling && p.vehicle) append(out.state, tagged(vehicleIcon(s.vehicleKind), s.vehicle));
        const bool listening = p.radio && (!s.radio.empty() || (p.track && !s.track.empty()));
        if (!pursuit && s.phase != Phase::Combat && listening) {
            append(out.state, tagged("📻", s.radio));
            if (p.track && s.track != s.radio) append(out.state, tagged("🎵", s.track));
        }
        const bool questShown = p.quest && !s.quest.empty() && (exploring || detailed);
        if (questShown && !pursuit && s.phase != Phase::Combat) append(out.state, tagged("📋", s.quest));
        if (p.progression && (detailed || (exploring && !listening && !questShown))) {
            if (p.lifePath) {
                if (s.lifePath == "Corpo") append(out.state, tagged("💼", t(Label::Corpo)));
                else if (s.lifePath == "Streetkid") append(out.state, tagged("💸", t(Label::Streetkid)));
                else if (s.lifePath == "Nomad") append(out.state, tagged("🏜️", t(Label::Nomad)));
            }
            if (p.level && s.level && *s.level > 0) append(out.state, tagged("📊", std::string(t(Label::Level)) + " " + std::to_string(*s.level)));
            if (detailed && p.streetCred && s.streetCred && *s.streetCred >= 0)
                append(out.state, tagged("⭐", std::string(t(Label::Cred)) + " " + std::to_string(*s.streetCred)));
        }
    }
    out.details = bounded(std::move(out.details));
    out.state = bounded(std::move(out.state));
    return out;
}
}
