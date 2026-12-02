#include "game_state.hpp"
#include "locale.hpp"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <RED4ext/RED4ext.hpp>
#include <string_view>
#include <RED4ext/GameEngine.hpp>
#include <RED4ext/Scripting/Utils.hpp>
#include <RED4ext/Scripting/CProperty.hpp>
#include <RED4ext/Scripting/Functions.hpp>
#include <RED4ext/RTTI/ERTTIType.hpp>

namespace cprpc {
namespace {
using H = RED4ext::Handle<RED4ext::IScriptable>;
using W = RED4ext::WeakHandle<RED4ext::IScriptable>;
enum class Result { Unavailable, Empty, Present };
// Read only the saved game preference, never write or require a framework.
// Cached by file modification time; retain last successful value during rewrites.
std::string gameLocale() {
    static std::string current = "en-us";
    static std::filesystem::file_time_type last{};
    static bool loaded = false;
    const auto* local = _wgetenv(L"LOCALAPPDATA");
    if (!local || !*local) return current;
    const auto path = std::filesystem::path(local) / L"CD Projekt Red" / L"Cyberpunk 2077" / L"UserSettings.json";
    std::error_code ec;
    auto stamp = std::filesystem::last_write_time(path, ec);
    if (ec || (loaded && stamp == last)) return current;
    auto size = std::filesystem::file_size(path, ec);
    if (ec || size == 0 || size > 2 * 1024 * 1024) return current;
    std::ifstream input(path, std::ios::binary);
    if (!input) return current;
    std::string json(static_cast<size_t>(size), '\0');
    if (!input.read(json.data(), static_cast<std::streamsize>(size))) return current;
    auto locale = settingsLocale(json);
    if (!locale.empty()) { current = std::move(locale); last = stamp; loaded = true; }
    return current;
}

RED4ext::CBaseFunction* method(RED4ext::IScriptable* instance, const char* name, bool allowScript = false) {
    auto* type = instance ? instance->GetType() : nullptr;
    auto* fn = type ? type->GetFunction(RED4ext::CName(name)) : nullptr;
    // Native-only by default; opt in for explicitly verified read-only script getters.
    if (!fn || (!fn->flags.isNative && !allowScript) || fn->flags.isStatic ||
        fn->params.Size() != 0 || !fn->returnType || !fn->returnType->type)
        return nullptr;
    return fn;
}
Result handleMethod(RED4ext::IScriptable* instance, const char* name, const char* inner, H& out, bool allowScript = false) {
    auto* fn = method(instance, name, allowScript);
    if (!fn) return Result::Unavailable;
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* expected = rtti ? rtti->GetClass(RED4ext::CName(inner)) : nullptr;
    if (!expected) return Result::Unavailable;
    auto* type = fn->returnType->type;
    switch (type->GetType()) {
    case RED4ext::rtti::ERTTIType::Handle:
        if (type->GetSize() != sizeof(H) ||
            static_cast<RED4ext::CRTTIHandleType*>(type)->GetInnerType() != expected ||
            !RED4ext::ExecuteFunction(static_cast<void*>(instance), fn, &out))
            return Result::Unavailable;
        break;
    case RED4ext::rtti::ERTTIType::WeakHandle: {
        W weak;
        if (type->GetSize() != sizeof(W) ||
            static_cast<RED4ext::CRTTIWeakHandleType*>(type)->GetInnerType() != expected ||
            !RED4ext::ExecuteFunction(static_cast<void*>(instance), fn, &weak))
            return Result::Unavailable;
        out = weak.Lock();
        break;
    }
    default: return Result::Unavailable;
    }
    if (!out.GetPtr()) return Result::Empty;
    auto* actual = out.GetPtr()->GetType();
    return actual && actual->IsA(expected) ? Result::Present : Result::Unavailable;
}
std::optional<bool> boolMethod(RED4ext::IScriptable* instance, const char* name, bool allowScript = false) {
    auto* fn = method(instance, name, allowScript);
    if (!fn || fn->returnType->type->GetName() != RED4ext::CName("Bool") ||
        fn->returnType->type->GetSize() != sizeof(bool)) return {};
    bool value = false;
    if (!RED4ext::ExecuteFunction(static_cast<void*>(instance), fn, &value)) return {};
    return value;
}
// Signatures below are checked against both game 2.50 REDS v14 bundles.
// Only explicitly selected read-only script methods may execute.
using R = RED4ext::rtti::IType;
bool named(R* type, const char* name, size_t size) {
    return type && type->GetName() == RED4ext::CName(name) && type->GetSize() == size;
}
bool objectIs(RED4ext::IScriptable* obj, const char* name) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti ? rtti->GetClass(RED4ext::CName(name)) : nullptr;
    return cls && obj && obj->GetType() && obj->GetType()->IsA(cls);
}
bool strongType(R* type, const char* inner) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti ? rtti->GetClass(RED4ext::CName(inner)) : nullptr;
    return cls && type && type->GetType() == RED4ext::rtti::ERTTIType::Handle &&
        type->GetSize() == sizeof(H) &&
        static_cast<RED4ext::CRTTIHandleType*>(type)->GetInnerType() == cls;
}
RED4ext::CBaseFunction* oneArg(RED4ext::IScriptable* obj, const char* name, bool script) {
    auto* cls = obj ? obj->GetType() : nullptr;
    auto* fn = cls ? cls->GetFunction(RED4ext::CName(name)) : nullptr;
    if (!fn || fn->flags.isStatic || (!script && !fn->flags.isNative) ||
        fn->params.Size() != 1 || !fn->params[0] || !fn->params[0]->type ||
        fn->params[0]->flags.isOut || !fn->returnType || !fn->returnType->type) return nullptr;
    return fn;
}
template<class T>
std::optional<T> scalar(RED4ext::IScriptable* obj, const char* name, const char* type, bool script = false) {
    auto* fn = method(obj, name, script);
    if (!fn || !named(fn->returnType->type, type, sizeof(T))) return {};
    T value{};
    if (!RED4ext::ExecuteFunction(static_cast<void*>(obj), fn, &value)) return {};
    return value;
}
std::string cleanText(const RED4ext::CString& value) {
    if (!value.Length() || value.Length() > 512 || !value.c_str()) return {};
    std::string text(value.c_str(), value.Length());
    if (text.starts_with("LocKey#") || text.starts_with("LocKey:") ||
        text.starts_with("UI-") || text == "None") return {};
    for (unsigned char ch : text) if (ch < 32 || ch == 127) return {};
    return text;
}
std::string textMethod(RED4ext::IScriptable* obj, const char* name) {
    auto value = scalar<RED4ext::CString>(obj, name, "String");
    return value ? cleanText(*value) : std::string{};
}
H namedSystem(RED4ext::IScriptable* container, const char* name) {
    H out;
    auto* fn = oneArg(container, "Get", false);
    if (!fn || !named(fn->params[0]->type, "CName", sizeof(RED4ext::CName)) ||
        !strongType(fn->returnType->type, "gameScriptableSystem")) return {};
    RED4ext::CName arg(name);
    RED4ext::StackArgs_t args;
    args.emplace_back(fn->params[0]->type, &arg);
    if (!RED4ext::ExecuteFunction(static_cast<void*>(container), fn, &out, args) ||
        !objectIs(out.GetPtr(), name)) return {};
    return out;
}
H development(RED4ext::IScriptable* system, H& player) {
    H out;
    auto* fn = oneArg(system, "GetDevelopmentData", true);
    if (!fn || !strongType(fn->params[0]->type, "gameObject") ||
        !strongType(fn->returnType->type, "PlayerDevelopmentData")) return {};
    RED4ext::StackArgs_t args;
    args.emplace_back(fn->params[0]->type, &player);
    if (!RED4ext::ExecuteFunction(static_cast<void*>(system), fn, &out, args) ||
        !objectIs(out.GetPtr(), "PlayerDevelopmentData")) return {};
    return out;
}
std::optional<int> proficiency(RED4ext::IScriptable* data, std::int32_t kind) {
    auto* fn = oneArg(data, "GetProficiencyLevel", true);
    if (!fn || !named(fn->params[0]->type, "gamedataProficiencyType", sizeof(kind)) ||
        fn->params[0]->type->GetType() != RED4ext::rtti::ERTTIType::Enum ||
        !named(fn->returnType->type, "Int32", sizeof(std::int32_t))) return {};
    std::int32_t value = -1;
    RED4ext::StackArgs_t args;
    args.emplace_back(fn->params[0]->type, &kind);
    if (!RED4ext::ExecuteFunction(static_cast<void*>(data), fn, &value, args) ||
        value < 0 || value > 10000) return {};
    return static_cast<int>(value);
}
std::string vehicleName(RED4ext::IScriptable* vehicle) {
    // The vehicle record carries a localization key. Prefer resolving it rather
    // than emitting the internal key or a generic entity display name.
    H record;
    if (handleMethod(vehicle, "GetRecord", "gamedataVehicle_Record", record) == Result::Present) {
        auto key = scalar<RED4ext::CName>(record.GetPtr(), "DisplayName", "CName");
        auto* rtti = RED4ext::CRTTISystem::Get();
        auto* fn = rtti ? rtti->GetFunction(RED4ext::CName("GetLocalizedTextByKey")) : nullptr;
        if (key && !key->IsNone() && fn && fn->flags.isNative && fn->flags.isStatic &&
            fn->params.Size() == 1 && fn->params[0] &&
            named(fn->params[0]->type, "CName", sizeof(RED4ext::CName)) &&
            fn->returnType && named(fn->returnType->type, "String", sizeof(RED4ext::CString))) {
            RED4ext::CString value;
            RED4ext::StackArgs_t args;
            args.emplace_back(fn->params[0]->type, &*key);
            if (RED4ext::ExecuteFunction(static_cast<void*>(vehicle), fn, &value, args)) {
                auto text = cleanText(value);
                if (!text.empty()) return text;
            }
        }
    }
    return textMethod(vehicle, "GetDisplayName");
}
std::string localizedKey(RED4ext::IScriptable* ctx, RED4ext::CName key) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* fn = rtti ? rtti->GetFunction(RED4ext::CName("GetLocalizedTextByKey")) : nullptr;
    if (key.IsNone() || !fn || !fn->flags.isNative || !fn->flags.isStatic ||
        fn->params.Size() != 1 || !fn->params[0] ||
        !named(fn->params[0]->type, "CName", sizeof(key)) ||
        !fn->returnType || !named(fn->returnType->type, "String", sizeof(RED4ext::CString))) return {};
    RED4ext::CString value;
    RED4ext::StackArgs_t args;
    args.emplace_back(fn->params[0]->type, &key);
    if (!RED4ext::ExecuteFunction(static_cast<void*>(ctx), fn, &value, args)) return {};
    return cleanText(value);
}
std::string nameText(RED4ext::IScriptable* ctx, const char* methodName, bool scripted) {
    auto key = scalar<RED4ext::CName>(ctx, methodName, "CName", scripted);
    if (!key || key->IsNone()) return {};
    auto text = localizedKey(ctx, *key);
    if (!text.empty()) return text;
    auto* raw = key->ToString();
    if (!raw) return {};
    // Permit readable station/track names but never expose internal identifiers.
    std::string name(raw);
    if (name.find(' ') == std::string::npos && name.find('.') == std::string::npos) return {};
    if (name.find('_') != std::string::npos) return {};
    return cleanText(RED4ext::CString(raw));
}
void readRadio(RED4ext::IScriptable* player, RED4ext::IScriptable* vehicle, GameSample& out) {
    if (vehicle) {
        const auto active = boolMethod(vehicle, "IsRadioReceiverActive");
        out.diagnostic += std::string("; vehicleRadio=") + (active ? (*active ? "on" : "off") : "unavailable");
        if (active && *active) {
            out.snapshot.radio = nameText(vehicle, "GetRadioReceiverStationName", false);
            out.snapshot.track = nameText(vehicle, "GetRadioReceiverTrackName", false);
            return;
        }
    }
    H radio;
    if (handleMethod(player, "GetPocketRadio", "PocketRadio", radio, true) != Result::Present) {
        out.diagnostic += "; radioport=unavailable"; return;
    }
    const auto active = boolMethod(radio.GetPtr(), "IsActive", true);
    out.diagnostic += std::string("; radioport=") + (active ? (*active ? "on" : "off") : "unavailable");
    if (active && *active) {
        out.snapshot.radio = nameText(radio.GetPtr(), "GetStationName", true);
        out.snapshot.track = nameText(radio.GetPtr(), "GetTrackName", true);
    }
}
H handleProperty(RED4ext::IScriptable* obj, const char* property, const char* inner) {
    auto* type = obj ? obj->GetType() : nullptr;
    auto* prop = type ? type->GetProperty(RED4ext::CName(property)) : nullptr;
    if (!prop || !strongType(prop->type, inner) ||
        (prop->flags.inValueHolder && !obj->GetValueHolder())) return {};
    auto result = prop->GetValue<H>(obj);
    return objectIs(result.GetPtr(), inner) ? result : H{};
}
// Stable district enum ranges verified against both 2.50 bundles and the SDK.
// Interior records fall back to their containing public district, not raw quest IDs.
std::string districtFallback(int id) {
    if (id >= 0 && id <= 2) return "Arasaka Waterfront";
    if (id >= 3 && id <= 11) return "Arroyo";
    if (id >= 12 && id <= 29) return "Badlands";
    if (id >= 30 && id <= 32) return "Charter Hill";
    if (id == 33) return "City Center";
    if (id >= 34 && id <= 41) return "Coastview";
    if (id >= 42 && id <= 53) return "Corpo Plaza";
    if (id >= 54 && id <= 61) return "Dogtown";
    if (id >= 62 && id <= 64) return "Downtown";
    if (id >= 65 && id <= 70) return "The Glen";
    if (id == 71) return "Heywood";
    if (id >= 72 && id <= 81) return "Japantown";
    if (id >= 82 && id <= 85) return "Kabuki";
    if (id == 86) return "Laguna Bend";
    if (id >= 88 && id <= 95) return "Little China";
    if (id >= 96 && id <= 97) return "Morro Rock";
    if (id == 98) return "North Badlands";
    if (id >= 99 && id <= 103) return "North Oak";
    if (id >= 104 && id <= 109) return "Northside";
    if (id == 110) return "Pacifica";
    if (id >= 111 && id <= 116) return "Rancho Coronado";
    if (id == 117) return "Santo Domingo";
    if (id >= 118 && id <= 122) return "South Badlands";
    if (id >= 123 && id <= 127) return "Vista del Rey";
    if (id == 128) return "Watson";
    if (id == 129) return "Wellsprings";
    if (id == 130) return "West Wind Estate";
    if (id == 131) return "Westbrook";
    return {};
}
std::string resolveText(RED4ext::IScriptable* ctx, const RED4ext::CString& raw) {
    auto text = cleanText(raw);
    if (!text.empty()) return text;
    if (!raw.Length() || raw.Length() > 512 || !raw.c_str()) return {};
    return localizedKey(ctx, RED4ext::CName(raw.c_str()));
}
std::string districtName(RED4ext::IScriptable* record, std::string& diagnostic) {
    auto raw = scalar<RED4ext::CString>(record, "LocalizedName", "String");
    auto text = raw ? resolveText(record, *raw) : std::string{};
    auto* fn = method(record, "Type");
    std::optional<std::int32_t> district;
    if (fn && fn->returnType->type->GetType() == RED4ext::rtti::ERTTIType::Enum)
        district = scalar<std::int32_t>(record, "Type", "gamedataDistrict");
    diagnostic += "; districtType=" + (district ? std::to_string(*district) : std::string("unavailable"));
    if (!text.empty()) { diagnostic += "; districtNameSource=localized"; return text; }
    if (district) {
        text = districtFallback(*district);
        if (!text.empty()) { diagnostic += "; districtNameSource=enum"; return text; }
    }
    diagnostic += "; districtNameSource=unavailable";
    return {};
}
bool weakType(R* type, const char* inner) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti ? rtti->GetClass(RED4ext::CName(inner)) : nullptr;
    return cls && type && type->GetType() == RED4ext::rtti::ERTTIType::WeakHandle &&
        type->GetSize() == sizeof(W) &&
        static_cast<RED4ext::CRTTIWeakHandleType*>(type)->GetInnerType() == cls;
}
std::string typeName(R* type) {
    if (!type) return "missing";
    const auto* name = type->GetName().ToString();
    return name ? std::string(name) : "unnamed";
}
std::string signature(RED4ext::CBaseFunction* fn) {
    if (!fn) return "missing";
    std::string result = std::string(fn->flags.isNative ? "native" : "script") +
        (fn->flags.isStatic ? "-static" : "-instance") + "(";
    for (std::uint32_t i = 0; i < fn->params.Size(); ++i) {
        if (i) result += ",";
        result += typeName(fn->params[i] ? fn->params[i]->type : nullptr);
    }
    return result + ")->" + typeName(fn->returnType ? fn->returnType->type : nullptr);
}
// JournalQuest.GetTitle returns a String, which may contain a LocKey# token.
// String localization and CName localization use different representations.
std::string localizedString(RED4ext::IScriptable* ctx, const RED4ext::CString& raw,
                            std::string& diagnostic) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* fn = rtti ? rtti->GetFunction(RED4ext::CName("GetLocalizedText")) : nullptr;
    if (!fn || !fn->flags.isNative || !fn->flags.isStatic ||
        fn->params.Size() != 1 || !fn->params[0] || !fn->params[0]->type ||
        !fn->returnType || !named(fn->returnType->type, "String", sizeof(RED4ext::CString))) {
        diagnostic += "; questStringResolver=unavailable"; return {};
    }
    auto* argType = fn->params[0]->type;
    if (argType->GetType() != RED4ext::rtti::ERTTIType::ScriptReference ||
        argType->GetSize() != sizeof(RED4ext::ScriptRef<RED4ext::CString>)) {
        diagnostic += "; questStringResolver=unsupported-reference"; return {};
    }
    auto* inner = static_cast<RED4ext::CRTTIScriptReferenceType*>(argType)->innerType;
    if (!named(inner, "String", sizeof(RED4ext::CString)) || fn->params[0]->flags.isOut) {
        diagnostic += "; questStringResolver=unsupported-inner"; return {};
    }
    // Non-owning reference to a local CString; keep both alive for the synchronous call.
    RED4ext::CString input(raw), output;
    RED4ext::ScriptRef<RED4ext::CString> ref{};
    ref.innerType = inner;
    ref.ref = &input;
    ref.hash = argType->GetName();
    RED4ext::StackArgs_t args;
    args.emplace_back(argType, &ref);
    if (!RED4ext::ExecuteFunction(static_cast<void*>(ctx), fn, &output, args)) {
        diagnostic += "; questStringResolver=call-failed"; return {};
    }
    auto text = cleanText(output);
    if (text == std::string(raw.c_str(), raw.Length())) text.clear();
    diagnostic += std::string("; questStringResolver=") + (text.empty() ? "unresolved" : "resolved");
    return text;
}
std::string questTitle(RED4ext::IScriptable* ctx, const RED4ext::CString& raw,
                       std::string& diagnostic) {
    auto text = cleanText(raw);
    if (!text.empty()) { diagnostic += "; questTitleSource=plain"; return text; }
    if (!raw.Length() || raw.Length() > 512 || !raw.c_str()) return {};
    const std::string_view key(raw.c_str(), raw.Length());
    diagnostic += std::string("; questTitleKind=") +
        (key.starts_with("LocKey#") ? "primary-key" : key.starts_with("LocKey:") ? "loc-key" :
         key.starts_with("UI-") ? "ui-key" : "other") +
        "; questTitleBytes=" + std::to_string(raw.Length());
    text = localizedString(ctx, raw, diagnostic);
    if (!text.empty()) { diagnostic += "; questTitleSource=string"; return text; }
    // Retain the existing CName resolver for secondary keys.
    text = resolveText(ctx, raw);
    if (!text.empty()) diagnostic += "; questTitleSource=cname";
    return text;
}
void readQuest(RED4ext::GameInstance* game, GameSample& out) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti ? rtti->GetClass(RED4ext::CName("gameJournalManager")) : nullptr;
    auto* manager = cls ? game->GetSystem(cls) : nullptr;
    if (!objectIs(manager, "gameJournalManager")) {
        out.diagnostic += "; trackedQuest=manager-unavailable"; return;
    }
    H entry;
    auto tracked = handleMethod(manager, "GetTrackedEntry", "gameJournalEntry", entry);
    if (tracked != Result::Present) {
        out.diagnostic += tracked == Result::Empty ? "; trackedQuest=none" : "; trackedQuest=tracked-getter-unavailable";
        return;
    }
    auto* parent = oneArg(manager, "GetParentEntry", false);
    std::string chain, reason = "depth-limit";
    for (unsigned i = 0; i < 12 && entry.GetPtr(); ++i) {
        auto* current = entry.GetPtr();
        if (!chain.empty()) chain += ">";
        chain += typeName(current->GetType());
        if (objectIs(current, "gameJournalQuest")) {
            auto* title = oneArg(current, "GetTitle", false);
            if (!title || !(strongType(title->params[0]->type, "gameIJournalManager") ||
                             strongType(title->params[0]->type, "gameJournalManager")) ||
                !named(title->returnType->type, "String", sizeof(RED4ext::CString))) {
                auto* raw = current->GetType()->GetFunction(RED4ext::CName("GetTitle"));
                reason = "title-signature:" + signature(raw);
                break;
            }
            H managerRef(manager);
            RED4ext::CString result;
            RED4ext::StackArgs_t args;
            args.emplace_back(title->params[0]->type, &managerRef);
            if (!RED4ext::ExecuteFunction(static_cast<void*>(current), title, &result, args)) {
                reason = "title-call-failed"; break;
            }
            out.snapshot.quest = questTitle(current, result, out.diagnostic);
            reason = out.snapshot.quest.empty() ?
                (result.Length() ? "title-localization-failed" : "title-empty") : "present";
            break;
        }
        if (!parent || !weakType(parent->params[0]->type, "gameJournalEntry") ||
            !weakType(parent->returnType->type, "gameJournalEntry")) {
            auto* raw = manager->GetType()->GetFunction(RED4ext::CName("GetParentEntry"));
            reason = "parent-signature:" + signature(raw); break;
        }
        W child(entry), result;
        RED4ext::StackArgs_t args;
        args.emplace_back(parent->params[0]->type, &child);
        if (!RED4ext::ExecuteFunction(static_cast<void*>(manager), parent, &result, args)) {
            reason = "parent-call-failed"; break;
        }
        auto next = result.Lock();
        if (!next.GetPtr()) { reason = "parent-empty"; break; }
        if (next.GetPtr() == current) { reason = "parent-cycle"; break; }
        if (!objectIs(next.GetPtr(), "gameJournalEntry")) { reason = "parent-type-mismatch"; break; }
        entry = std::move(next);
    }
    out.diagnostic += "; trackedQuest=" + reason + "; journalChain=" + chain;
}
void readWorld(RED4ext::GameInstance* game, H& player, GameSample& out) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* cls = rtti ? rtti->GetClass(RED4ext::CName("gameScriptableSystemsContainer")) : nullptr;
    auto* container = cls ? game->GetSystem(cls) : nullptr;
    if (!objectIs(container, "gameScriptableSystemsContainer")) {
        out.diagnostic += "; scriptable systems unavailable";
        return;
    }
    auto prevention = namedSystem(container, "PreventionSystem");
    if (prevention.GetPtr()) {
        auto heat = scalar<std::uint32_t>(prevention.GetPtr(), "GetHeatStageAsInt", "Uint32", true);
        if (heat && *heat <= 5) out.snapshot.heat = static_cast<int>(*heat);
        H district, record, parent;
        auto dr = handleMethod(prevention.GetPtr(), "GetCurrentDistrict", "District", district, true);
        if (dr != Result::Present) {
            auto manager = handleProperty(prevention.GetPtr(), "m_districtManager", "DistrictManager");
            if (manager.GetPtr()) dr = handleMethod(manager.GetPtr(), "GetCurrentDistrict", "District", district, true);
        }
        auto rr = dr == Result::Present ? handleMethod(district.GetPtr(), "GetDistrictRecord", "gamedataDistrict_Record", record, true) : Result::Unavailable;
        if (rr != Result::Present && dr == Result::Present) {
            record = handleProperty(district.GetPtr(), "m_districtRecord", "gamedataDistrict_Record");
            if (record.GetPtr()) rr = Result::Present;
        }
        auto resultName = [](Result result) { return result == Result::Present ? "present" : result == Result::Empty ? "empty" : "unsupported"; };
        out.diagnostic += std::string("; districtGetter=") + resultName(dr) + "; districtRecord=" + resultName(rr);
        if (rr == Result::Present) {
            out.snapshot.district = districtName(record.GetPtr(), out.diagnostic);
            out.diagnostic += std::string("; districtText=") + (out.snapshot.district.empty() ? "empty-or-unsupported" : "present");
            if (handleMethod(record.GetPtr(), "ParentDistrictHandle", "gamedataDistrict_Record", parent) == Result::Present ||
                handleMethod(record.GetPtr(), "ParentDistrict", "gamedataDistrict_Record", parent) == Result::Present) {
                std::string parentDiagnostic;
                auto main = districtName(parent.GetPtr(), parentDiagnostic);
                if (!main.empty() && main != out.snapshot.district)
                    { out.snapshot.subdistrict = out.snapshot.district; out.snapshot.district = main; }
            }
        }
    }
    auto progression = namedSystem(container, "PlayerDevelopmentSystem");
    if (progression.GetPtr()) {
        auto data = development(progression.GetPtr(), player);
        if (data.GetPtr()) {
            // Verified values in vanilla and SDK enum: Level=14, StreetCred=17.
            out.snapshot.level = proficiency(data.GetPtr(), 14);
            out.snapshot.streetCred = proficiency(data.GetPtr(), 17);
            auto life = scalar<std::int32_t>(data.GetPtr(), "GetLifePath", "gamedataLifePath", true);
            if (life) {
                switch (*life) {
                    case 0: out.snapshot.lifePath = "Corpo"; break;
                    case 1: out.snapshot.lifePath = "Nomad"; break;
                    case 2: out.snapshot.lifePath = "Streetkid"; break;
                }
            }
        }
    }
    out.diagnostic += std::string("; prevention=") + (prevention.GetPtr() ? "yes" : "unavailable") +
        "; progression=" + (progression.GetPtr() ? "yes" : "unavailable") +
        "; heat=" + (out.snapshot.heat ? std::to_string(*out.snapshot.heat) : "unavailable") +
        "; district=" + (out.snapshot.district.empty() ? "unavailable" : out.snapshot.district) +
        "; level=" + (out.snapshot.level ? std::to_string(*out.snapshot.level) : "unavailable") +
        "; streetCred=" + (out.snapshot.streetCred ? std::to_string(*out.snapshot.streetCred) : "unavailable") +
        "; lifePath=" + (out.snapshot.lifePath.empty() ? "unavailable" : out.snapshot.lifePath);
}
}
GameSample readGame() {
    GameSample out;
    out.snapshot.locale = gameLocale();
    auto* engine = RED4ext::CGameEngine::Get();
    auto* rtti = RED4ext::CRTTISystem::Get();
    if (!engine || !engine->framework || !rtti) {
        out.diagnostic = "engine/framework/RTTI not ready"; return out;
    }
    auto* game = engine->framework->gameInstance;
    if (!game) { out.diagnostic = "game instance unavailable"; return out; }
    auto* cls = rtti->GetClass(RED4ext::CName("cpPlayerSystem"));
    auto* system = cls ? game->GetSystem(cls) : nullptr;
    if (!system) { out.diagnostic = "player system unavailable"; return out; }

    H player;
    const auto result = handleMethod(system, "GetLocalPlayerMainGameObject", "gameObject", player);
    if (result == Result::Unavailable) {
        out.diagnostic = "GetLocalPlayerMainGameObject: unavailable or unsupported signature"; return out;
    }
    if (result == Result::Empty) {
        out.snapshot.phase = Phase::NoPlayer;
        out.diagnostic = "no local player"; return out;
    }
    auto* p = player.GetPtr();
    auto* playerType = rtti->GetClass(RED4ext::CName("PlayerPuppet"));
    if (!playerType || !p->GetType() || !p->GetType()->IsA(playerType)) {
        out.diagnostic = "local controlled object is not PlayerPuppet"; return out;
    }
    const auto combat = boolMethod(p, "IsInCombat", true);
    H mounted;
    const auto vehicle = handleMethod(p, "GetMountedVehicle", "vehicleBaseObject", mounted, true);
    const auto driver = vehicle == Result::Present ? boolMethod(mounted.GetPtr(), "IsPlayerDriver") : std::optional<bool>{};
    out.diagnostic = std::string("player attached; combat=") +
        (combat ? (*combat ? "yes" : "no") : "unavailable") +
        "; mounted=" + (vehicle == Result::Present ? "yes" :
            vehicle == Result::Empty ? "no" : "unavailable") +
        "; driver=" + (driver ? (*driver ? "yes" : "no") : "unavailable");
    if (vehicle == Result::Present) {
        out.snapshot.passengerConfirmed = driver.has_value() && !*driver;
        auto* v = mounted.GetPtr();
        out.snapshot.vehicle = vehicleName(v);
        if (objectIs(v, "vehicleBikeBaseObject")) out.snapshot.vehicleKind = VehicleKind::Motorcycle;
        else if (objectIs(v, "vehicleAVBaseObject")) out.snapshot.vehicleKind = VehicleKind::AirVehicle;
        else if (objectIs(v, "vehicleCarBaseObject")) out.snapshot.vehicleKind = VehicleKind::Car;
    }
    out.diagnostic += "; vehicleName=" + (out.snapshot.vehicle.empty() ? std::string("unavailable") : out.snapshot.vehicle);
    readWorld(game, player, out);
    readRadio(p, vehicle == Result::Present ? mounted.GetPtr() : nullptr, out);
    readQuest(game, out);
    out.diagnostic += "; station=" + (out.snapshot.radio.empty() ? std::string("unavailable") : out.snapshot.radio) +
        "; track=" + (out.snapshot.track.empty() ? std::string("unavailable") : out.snapshot.track);
    // Wanted level outranks combat and driving. Mounted is not necessarily driving.
    if (out.snapshot.heat && *out.snapshot.heat > 0) out.snapshot.phase = Phase::Pursuit;
    else if (combat && *combat) out.snapshot.phase = Phase::Combat;
    else if (driver && *driver) out.snapshot.phase = Phase::Driving;
    else if (vehicle == Result::Present) out.snapshot.phase = Phase::Mounted;
    else out.snapshot.phase = Phase::InWorld;
    return out;
}
}
