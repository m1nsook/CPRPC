# Development

- Native RED4ext lifecycle: callback pump on the game thread, generic presence, periodic refresh, shutdown cleanup.
- Game-state reader: verify player attachment and save transitions first; then district, vehicle, combat, wanted level, progression, quests and radio. Unknown fields must be omitted, not invented.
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
