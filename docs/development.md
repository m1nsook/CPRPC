# Development

- Native RED4ext lifecycle: callback pump on the game thread, generic presence, periodic refresh, shutdown cleanup.
- 0.1.0 baseline: user confirmed successful native build, Discord presence and clean RED4ext unload on game 2.50. Commit c861801b6284b9bb18feb70eb1e2aa6a2b0c72.
- 0.2.0: experimental native-only reflected player, combat and mounted queries on the Running callback; signature and return type checks, no raw offsets or script bytecode invocation. Unknown fields omitted; mounted does not imply driving. Sample every 2 seconds, minimum 15 seconds between activity requests, 60-second refresh. Verify method availability, load/return-to-menu transitions and shutdown in-game. District, vehicle names, wanted level, progression, quests and radio remain pending.
- Presence renderer: session timer and CPRPC link button are wired. Optional large/small asset keys and hover text are implemented, disabled by default until the application assets are registered. Clickable details and state are supported by the SDK but not configured yet. No join or multiplayer features.
- SDK verification: the supplied Windows x64 release archive contains both headers, the import library and DLL at the documented paths. The selected C++ SDK calls have passed a header-only Clang syntax check; a full MSVC link and game test remain required. The RED4ext Running callback signature and behavior were also checked against the pinned SDK headers.
- Privacy: quest names opt-in; settings integration with M1 Arc 1.1.0 remains optional. Current rules are internal; no settings interface is implemented yet.
- Diagnostics: log lifecycle and SDK update results through RED4ext, with no credentials or user identifiers.
- Persistent Discord Game Stats Widgets: investigate application eligibility with Discord before implementing a backend. No account linking, telemetry or remote storage in the initial mod.

## Release gates

1. Public application ID configured and Windows x64 SDK received. Preserve its third-party license notices in the local package.
2. Build Windows x64 with the pinned RED4ext SDK and official Social SDK.
3. Test Discord absent, present, restarted, and game shutdown. Verify runtime loader placement, update limits and cleanup.
4. Verify game-state data and privacy behavior on game 2.50 before advertising dynamic activity.
5. Check redistribution terms for the SDK and artwork before packaging.

## References

- https://docs.red4ext.com/mod-developers/custom-game-states
- https://discord.com/developers/docs/social-sdk/index.html
- https://discord.com/developers/docs/social-sdk/classdiscordpp_1_1Client.html

- 0.2.1: Correct player lookup to cpPlayerSystem.GetLocalPlayerMainGameObject (reference: CP2077 Kineticle Native protection.hpp). Validate handle inner type and PlayerPuppet. Allow the known mounted getter with checked signature. Log effective application ID, outbound request and callback latency. No change to default Discord application ownership. Native verification pending.

- 0.2.2: RED4ext v1.31.1 StateSystem::Run erases any callback returning true. RunningState::OnUpdate ignores the aggregate result; the CPRPC update callback must return false on every path to remain registered. Enter/exit still return true. Added 30-second heartbeat with sample/request counts and read-only IsPlayerDriver probe. Source: https://github.com/WopsS/RED4ext/blob/v1.31.1/src/dll/Systems/StateSystem.cpp . Native retest pending.

- 0.3.0: confirm 0.2.2 baseline; implement multiple read-only getters from supplied vanilla and modded script definition tables. See game-api.md. Preserve default application ID, SDK and update callback; full game caches are not committed.

- 0.4.0: M1 Arc 1.1.0 exact version integration using checked native global functions, data-only tabs and conditional rows, immersive/minimal/detailed formatting, privacy switches, stars/text, immediate disable and diagnostics. District getter/record/name stage diagnostics; actual district repair pending. No new dependencies. Existing Discord ID default unchanged.

- 0.5.0: read-only district manager/record fallback, localization, vehicle radio and Radioport station/track, journal parent traversal and tracked quest title (opt-in). No dynamic artwork changes. Native verification pending.

- 0.5.1: confirmed radio station and track for both sources, M1 Arc connection, pursuit and vehicle. District record present but name empty or unsupported; use verified gamedataDistrict enum, prefer localized names and strong parent getter. Quest reader now distinguishes every stage (manager, tracked entry, chain, signature, title invocation, localization). Accept known manager handle types and resolve localization keys. Log actual quest/district settings; no quest title in diagnostic chain. Runtime verification pending.

- 0.5.2: log confirmed quest=on and objective > phase > quest traversal, followed by title-localization-failed. Add native GetLocalizedText(script_ref<String>) using a checked non-owning SDK ScriptRef, retain CName fallback, log resolver outcome and key kind without dumping raw keys. District and radio unchanged. Native build and runtime testing pending.

- 0.5.2 build correction: include the SDK umbrella header before any individual RED4ext headers; NativeTypes is already included by it. Remove redundant RED4EXT_HEADER_ONLY compiler definition (Common.hpp sets it automatically when RED4EXT_STATIC_LIB is absent). Keep the SDK CMake header-only option enabled. No gameplay changes.

- 0.5.2: tracked quest title localization confirmed in-game. Remove Discord download button and its M1 Arc setting at the author's request. Keep the existing Nexus project metadata in the M1 Arc header.

- 1.0.0: synchronize CMake, RED4ext and M1 Arc versions; update release-facing documentation. Gameplay code unchanged. Final native package, smoke test, distribution rights and application ID authorization must be verified before publishing.
