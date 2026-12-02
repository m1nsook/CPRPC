#include "presence.hpp"
#include "locale.hpp"
#include <string_view>
#include <vector>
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
// Compact Discord clients have a variable pixel width. Use a conservative
// display-cell estimate, not the SDK byte limit, for Immersive/Minimal.
// Preserve UTF-8 code points and common combining/emoji sequences when eliding.
struct Glyph { size_t end; unsigned width; };
std::vector<Glyph> glyphs(std::string_view text) {
    std::vector<Glyph> result;
    bool joined = false;
    bool regional = false;
    for (size_t i = 0; i < text.size();) {
        auto b = static_cast<unsigned char>(text[i++]);
        unsigned cp = b;
        unsigned n = 0;
        if ((b & 0xE0) == 0xC0) { cp = b & 0x1F; n = 1; }
        else if ((b & 0xF0) == 0xE0) { cp = b & 0x0F; n = 2; }
        else if ((b & 0xF8) == 0xF0) { cp = b & 0x07; n = 3; }
        while (n && i < text.size() && (static_cast<unsigned char>(text[i]) & 0xC0) == 0x80) {
            cp = (cp << 6) | (static_cast<unsigned char>(text[i++]) & 0x3F);
            --n;
        }
        const bool mark = (cp >= 0x300 && cp <= 0x36F) || (cp >= 0xFE00 && cp <= 0xFE0F) ||
            (cp >= 0x1F3FB && cp <= 0x1F3FF) || (cp >= 0xE0100 && cp <= 0xE01EF) ||
            (cp >= 0x064B && cp <= 0x065F) || cp == 0x0670 ||
            (cp >= 0x0E31 && cp <= 0x0E31) || (cp >= 0x0E34 && cp <= 0x0E3A) ||
            (cp >= 0x0E47 && cp <= 0x0E4E) || cp == 0x20E3;
        const bool flag = cp >= 0x1F1E6 && cp <= 0x1F1FF;
        const bool wide = (cp >= 0x1100 && cp <= 0x115F) || (cp >= 0x2E80 && cp <= 0xA4CF) ||
            (cp >= 0xAC00 && cp <= 0xD7A3) || (cp >= 0xF900 && cp <= 0xFAFF) ||
            (cp >= 0xFE10 && cp <= 0xFE6F) || (cp >= 0xFF01 && cp <= 0xFF60) ||
            (cp >= 0xFFE0 && cp <= 0xFFE6) || (cp >= 0x1F000 && cp <= 0x1FAFF) ||
            (cp >= 0x20000 && cp <= 0x3FFFF);
        if (!result.empty() && (mark || cp == 0x200D || joined || (flag && regional))) {
            result.back().end = i;
            if ((joined && wide) || cp == 0xFE0F || cp == 0x20E3) result.back().width = 2;
        } else {
            result.push_back({i, wide ? 2u : 1u});
        }
        joined = cp == 0x200D;
        regional = flag && !regional;
    }
    return result;
}
constexpr unsigned compactWidth = 34;
std::string compact(std::string text) {
    const auto units = glyphs(text);
    unsigned width = 0;
    for (const auto& g : units) width += g.width;
    if (width <= compactWidth && text.size() <= limit) return bounded(std::move(text));
    size_t end = 0;
    width = 0;
    for (const auto& g : units) {
        if (width + g.width > compactWidth - 1 || g.end > limit - 3) break;
        width += g.width;
        end = g.end;
    }
    text.resize(end);
    while (!text.empty() && text.back() == ' ') text.pop_back();
    return text + "…";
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
std::string tagged(bool enabled, std::string_view emoji, std::string_view value) {
    if (value.empty()) return {};
    if (!enabled) return std::string(value);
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
    auto t = [&](Label label) { return localized(p.language.empty() ? s.locale : p.language, label); };
    auto tag = [&](std::string_view emoji, std::string_view value) { return tagged(p.emojis, emoji, value); };
    const auto category = p.vehicleCategory ? vehicleIcon(s.vehicleKind) : std::string_view("🚘");
    const bool minimal = p.style == Style::Minimal;
    const bool detailed = p.style == Style::Detailed;
    const bool traveling = s.phase == Phase::Mounted || s.phase == Phase::Driving;
    const bool pursuit = s.phase == Phase::Pursuit;
    const bool exploring = s.phase == Phase::InWorld || s.phase == Phase::Exploring;
    const auto heat = p.activity && p.heat && s.heat ? *s.heat : 0;
    const auto location = p.district && !minimal ? s.district : std::string{};
    const auto subdistrict = p.district && p.subdistrict && !minimal && s.subdistrict != location ? s.subdistrict : std::string{};
    if (!detailed) {
        const auto finish = [&]() {
            out.details = compact(std::move(out.details));
            out.state = compact(std::move(out.state));
            return std::optional<Presence>(std::move(out));
        };
        switch (s.phase) {
        case Phase::NoPlayer: out.details = tag("🎮", t(p.activity ? Label::NoPlayer : Label::Playing)); return finish();
        case Phase::Menu: out.details = tag("🎮", t(p.activity ? Label::Menu : Label::Playing)); return finish();
        case Phase::Loading: out.details = tag("⏳", t(p.activity ? Label::Loading : Label::Playing)); return finish();
        case Phase::Unknown: out.details = tag("🎮", t(Label::Playing)); return finish();
        default: break;
        }
        const bool danger = pursuit || s.phase == Phase::Combat;
        // A single primary activity; never let radio/quests obscure a pursuit or fight.
        if (p.activity && pursuit) {
            out.details = tag(heat == 5 ? "⚠️" : "🚨", t(heat == 5 ? Label::MaxTac : Label::Pursuit));
            append(out.details, wanted(heat, p.stars, t(Label::Wanted)));
        } else if (p.activity && s.phase == Phase::Combat) {
            out.details = tag("🔫", t(Label::Conflict));
        } else if (!minimal && !danger && p.radio && p.track && !s.track.empty()) {
            out.details = tag("📻", s.track);
        } else if (!minimal && !danger && p.radio && !s.radio.empty()) {
            out.details = tag("📻", s.radio);
        } else if (!minimal && !danger && traveling && p.vehicle && !s.vehicle.empty()) {
            out.details = tag(category, s.vehicle);
        } else if (!minimal && !danger && p.quest && !s.quest.empty()) {
            out.details = tag("🎯", s.quest);
        } else if (p.activity && traveling) {
            if (s.phase == Phase::Driving) out.details = tag(p.vehicle && !minimal ? category : "🚘", t(Label::Driving));
            else out.details = tag(s.passengerConfirmed ? "🚕" : "🚘", t(s.passengerConfirmed ? Label::Passenger : Label::Traveling));
        } else if (!minimal && !danger && p.progression && exploring) {
            if (p.lifePath) {
                if (s.lifePath == "Corpo") out.details = tag("💼", t(Label::Corpo));
                else if (s.lifePath == "Streetkid") out.details = tag("💸", t(Label::Streetkid));
                else if (s.lifePath == "Nomad") out.details = tag("🏜️", t(Label::Nomad));
            }
            if (p.level && s.level && *s.level > 0) {
                auto level = std::string(t(Label::Level)) + " " + std::to_string(*s.level);
                if (out.details.empty()) out.details = tag("📊", level);
                else append(out.details, level);
            }
        }
        if (out.details.empty() && p.activity && exploring) out.details = tag("🚶", t(Label::Exploring));
        if (!minimal) {
            std::string place = location;
            append(place, subdistrict);
            out.state = tag("🗺️", place);
        }
        if (out.details.empty()) {
            if (!out.state.empty()) { out.details = std::move(out.state); out.state.clear(); }
            else out.details = tag("🎮", t(Label::Playing));
        }
        return finish();
    }
    if (!p.activity) {
        if (s.phase == Phase::NoPlayer || s.phase == Phase::Menu || s.phase == Phase::Loading || s.phase == Phase::Unknown) {
            out.details = tag("🎮", t(Label::Playing)); return out;
        }
        if (location.empty() && subdistrict.empty()) out.details = tag("🎮", t(Label::Playing));
    } else switch (s.phase) {
    case Phase::NoPlayer: out.details = tag("🎮", t(Label::NoPlayer)); return out;
    case Phase::Menu: out.details = tag("🎮", t(Label::Menu)); return out;
    case Phase::Loading: out.details = tag("⏳", t(Label::Loading)); return out;
    case Phase::Unknown: out.details = tag("🎮", t(Label::Playing)); return out;
    case Phase::Mounted: out.details = tag(s.passengerConfirmed ? "🚕" : "🚘", t(s.passengerConfirmed ? Label::Passenger : Label::Traveling)); break;
    case Phase::Driving: out.details = tag(p.vehicle && !minimal ? category : "🚘", t(Label::Driving)); break;
    case Phase::Combat: out.details = tag("🔫", t(Label::Conflict)); break;
    case Phase::Pursuit: out.details = tag(heat == 5 ? "⚠️" : "🚨", t(heat == 5 ? Label::MaxTac : Label::Pursuit)); break;
    default: out.details = location.empty() && subdistrict.empty() ? tag("🚶", t(Label::Exploring)) : std::string{}; break;
    }
    if (p.activity && exploring && location.empty() && subdistrict.empty()) append(out.details, tag("🌃", t(Label::NightCity)));
    if (p.activity && pursuit) append(out.details, wanted(heat, p.stars, t(Label::Wanted)));
    if (!minimal) {
        append(out.details, tag("🗺️", location));
        append(out.details, tag("📍", subdistrict));
        if (traveling && p.vehicle) append(out.state, tag(category, s.vehicle));
        const bool listening = p.radio && (!s.radio.empty() || (p.track && !s.track.empty()));
        if (!pursuit && s.phase != Phase::Combat && listening) {
            append(out.state, tag("📻", s.radio));
            if (p.track && s.track != s.radio) append(out.state, tag("🎵", s.track));
        }
        const bool questShown = p.quest && !s.quest.empty() && (exploring || detailed);
        if (questShown && !pursuit && s.phase != Phase::Combat) append(out.state, tag("🎯", s.quest));
        if (p.progression && (detailed || (exploring && !listening && !questShown))) {
            if (p.lifePath) {
                if (s.lifePath == "Corpo") append(out.state, tag("💼", t(Label::Corpo)));
                else if (s.lifePath == "Streetkid") append(out.state, tag("💸", t(Label::Streetkid)));
                else if (s.lifePath == "Nomad") append(out.state, tag("🏜️", t(Label::Nomad)));
            }
            if (p.level && s.level && *s.level > 0) append(out.state, tag("📊", std::string(t(Label::Level)) + " " + std::to_string(*s.level)));
            if (detailed && p.streetCred && s.streetCred && *s.streetCred >= 0)
                append(out.state, tag("⭐", std::string(t(Label::Cred)) + " " + std::to_string(*s.streetCred)));
        }
    }
    out.details = bounded(std::move(out.details));
    out.state = bounded(std::move(out.state));
    return out;
}
}
