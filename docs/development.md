# Development

- Native RED4ext lifecycle: callback pump on the game thread, generic presence, periodic refresh, shutdown cleanup.
- Game-state reader: verify player attachment and save transitions first; then district, vehicle, combat, wanted level, progression, quests and radio. Unknown fields must be omitted, not invented.
- Presence renderer: use application-specific artwork, tooltip text, session timer, clickable fields and optional buttons after assets are registered. No join or multiplayer features.
- Privacy: quest names opt-in; settings integration with M1 Arc 1.1.0 remains optional. Current rules are internal; no settings interface is implemented yet.
- Diagnostics: log lifecycle and SDK update results through RED4ext, with no credentials or user identifiers.
- Persistent Discord Game Stats Widgets: investigate application eligibility with Discord before implementing a backend. No account linking, telemetry or remote storage in the initial mod.

## Release gates

1. Obtain public application ID and official SDK archive.
2. Build Windows x64 with the pinned RED4ext SDK and official Social SDK.
3. Test Discord absent, present, restarted, and game shutdown. Verify runtime loader placement, update limits and cleanup.
4. Verify game-state data and privacy behavior on game 2.50 before advertising dynamic activity.
5. Check redistribution terms for the SDK and artwork before packaging.

## References

- https://docs.red4ext.com/mod-developers/custom-game-states
- https://discord.com/developers/docs/social-sdk/index.html
- https://discord.com/developers/docs/social-sdk/classdiscordpp_1_1Client.html
