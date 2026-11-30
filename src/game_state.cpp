#include "game_state.hpp"
#include <RED4ext/RED4ext.hpp>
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

RED4ext::CBaseFunction* method(RED4ext::IScriptable* instance, const char* name, bool allowScript = false) {
    auto* type = instance ? instance->GetType() : nullptr;
    auto* fn = type ? type->GetFunction(RED4ext::CName(name)) : nullptr;
    // Native-only by default; only the known mounted-vehicle getter permits script execution.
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
std::optional<bool> boolMethod(RED4ext::IScriptable* instance, const char* name) {
    auto* fn = method(instance, name);
    if (!fn || fn->returnType->type->GetName() != RED4ext::CName("Bool") ||
        fn->returnType->type->GetSize() != sizeof(bool)) return {};
    bool value = false;
    if (!RED4ext::ExecuteFunction(static_cast<void*>(instance), fn, &value)) return {};
    return value;
}
}
GameSample readGame() {
    GameSample out;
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
    const auto combat = boolMethod(p, "IsInCombat");
    H mounted;
    const auto vehicle = handleMethod(p, "GetMountedVehicle", "vehicleBaseObject", mounted, true);
    const auto driver = vehicle == Result::Present ? boolMethod(mounted.GetPtr(), "IsPlayerDriver") : std::optional<bool>{};
    out.diagnostic = std::string("player attached; combat=") +
        (combat ? (*combat ? "yes" : "no") : "unavailable") +
        "; mounted=" + (vehicle == Result::Present ? "yes" :
            vehicle == Result::Empty ? "no" : "unavailable") +
        "; driver=" + (driver ? (*driver ? "yes" : "no") : "unavailable");
    // Mounted is not necessarily driving (passengers are also mounted).
    if (combat && *combat) out.snapshot.phase = Phase::Combat;
    else if (driver && *driver) out.snapshot.phase = Phase::Driving;
    else if (vehicle == Result::Present) out.snapshot.phase = Phase::Mounted;
    else out.snapshot.phase = Phase::InWorld;
    return out;
}
}
