#include "arc_settings.hpp"
#include "locale.hpp"
#include <RED4ext/RED4ext.hpp>
#include <RED4ext/GameEngine.hpp>
#include <RED4ext/Scripting/Utils.hpp>
#include <RED4ext/Scripting/CProperty.hpp>
#include <RED4ext/Scripting/Functions.hpp>
#include <array>
namespace cprpc {
namespace {
constexpr auto modId = "m1nsook.cprpc";
RED4ext::IScriptable* context() {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* engine = RED4ext::CGameEngine::Get();
    auto* game = engine && engine->framework ? engine->framework->gameInstance : nullptr;
    auto* cls = rtti ? rtti->GetClass(RED4ext::CName("cpPlayerSystem")) : nullptr;
    return game && cls ? game->GetSystem(cls) : nullptr;
}
RED4ext::CBaseFunction* checked(const char* name, unsigned count, const char* ret, size_t size) {
    auto* rtti = RED4ext::CRTTISystem::Get();
    auto* fn = rtti ? rtti->GetFunction(RED4ext::CName(name)) : nullptr;
    if (!fn || !fn->flags.isNative || !fn->flags.isStatic || fn->params.Size() != count ||
        !fn->returnType || !fn->returnType->type ||
        fn->returnType->type->GetName() != RED4ext::CName(ret) ||
        fn->returnType->type->GetSize() != size) return nullptr;
    for (unsigned i = 0; i < count; ++i) {
        auto* arg = fn->params[i];
        if (!arg || !arg->type || arg->flags.isOut ||
            arg->type->GetName() != RED4ext::CName("String") ||
            arg->type->GetSize() != sizeof(RED4ext::CString)) return nullptr;
    }
    return fn;
}
std::string json(RED4ext::IScriptable* ctx, RED4ext::CBaseFunction* fn, const char* key) {
    RED4ext::CString mod(modId), setting(key), value;
    RED4ext::StackArgs_t args;
    args.emplace_back(fn->params[0]->type, &mod);
    args.emplace_back(fn->params[1]->type, &setting);
    if (!RED4ext::ExecuteFunction(static_cast<void*>(ctx), fn, &value, args) ||
        value.Length() > 100 || !value.c_str()) return {};
    return std::string(value.c_str(), value.Length());
}
}
ArcSettings readArcSettings() {
    ArcSettings out;
    auto* ctx = context();
    auto* version = checked("M1Arc_Version", 0, "String", sizeof(RED4ext::CString));
    auto* get = checked("M1Arc_GetJson", 2, "String", sizeof(RED4ext::CString));
    if (!ctx || !version || !get) return out;
    RED4ext::CString v;
    if (!RED4ext::ExecuteFunction(static_cast<void*>(ctx), version, &v) || !v.c_str()) return out;
    // Exact 1.1.0 contract; later versions must be verified before opt-in.
    if (!(v == "1.1.0")) { out.status = "unsupported M1 Arc version"; return out; }
    const auto enabled = json(ctx, get, "enabled");
    if (enabled != "true" && enabled != "false") {
        out.status = "M1 Arc 1.1.0: CPRPC schema not ready";
        return out;
    }
    out.status = "M1 Arc 1.1.0";
    out.privacy.enabled = enabled == "true";
    bool complete = true;
    auto boolean = [&](const char* key, bool& dest) {
        const auto value = json(ctx, get, key);
        if (value == "true") dest = true;
        else if (value == "false") dest = false;
        else complete = false;
    };
    boolean("timer", out.privacy.timer);
    boolean("district", out.privacy.district);
    boolean("vehicle", out.privacy.vehicle);
    boolean("level", out.privacy.level);
    boolean("streetCred", out.privacy.streetCred);
    boolean("lifePath", out.privacy.lifePath);
    boolean("heat", out.privacy.heat);
    // New settings default safely until the manifest is refreshed.
    const auto q = json(ctx, get, "quest");
    out.privacy.quest = q == "true";
    const auto radio = json(ctx, get, "radio");
    out.privacy.radio = radio != "false";
    const auto track = json(ctx, get, "track");
    out.privacy.track = track != "false";
    // Optional 1.0.1 fields: keep the original manifest compatible.
    auto optionalBoolean = [&](const char* key, bool& dest) {
        const auto value = json(ctx, get, key);
        if (value == "true") dest = true;
        else if (value == "false") dest = false;
    };
    optionalBoolean("emojis", out.privacy.emojis);
    optionalBoolean("vehicleCategory", out.privacy.vehicleCategory);
    optionalBoolean("subdistrict", out.privacy.subdistrict);
    optionalBoolean("activity", out.privacy.activity);
    const auto language = json(ctx, get, "language");
    if (language.size() >= 2 && language.front() == '"' && language.back() == '"')
        out.privacy.language = localeChoice(std::string_view(language).substr(1, language.size()-2));
    const auto style = json(ctx, get, "style");
    if (style == "\"Minimal\"") out.privacy.style = Style::Minimal;
    else if (style == "\"Detailed\"") out.privacy.style = Style::Detailed;
    else if (style != "\"Immersive\"") complete = false;
    const auto wanted = json(ctx, get, "wantedStyle");
    if (wanted == "\"Text\"") out.privacy.stars = false;
    else if (wanted != "\"Stars\"") complete = false;
    if (!complete) out.status = "M1 Arc 1.1.0: incomplete settings";
    return out;
}
void arcLog(const char* severity, const char* message) {
    auto* ctx = context();
    auto* fn = checked("M1Arc_Log", 3, "Bool", sizeof(bool));
    if (!ctx || !fn) return;
    RED4ext::CString mod(modId), level(severity), msg(message);
    RED4ext::StackArgs_t args;
    args.emplace_back(fn->params[0]->type, &mod);
    args.emplace_back(fn->params[1]->type, &level);
    args.emplace_back(fn->params[2]->type, &msg);
    bool accepted = false;
    RED4ext::ExecuteFunction(static_cast<void*>(ctx), fn, &accepted, args);
}
}
