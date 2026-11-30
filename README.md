# CPRPC

Native Discord Rich Presence for Cyberpunk 2077.

Target: Cyberpunk 2077 2.50, RED4ext 1.31.1+, Windows x64. No CET dependency. M1 Arc integration is planned and will be optional.

## Development status

Early development. The native entry point and local Social SDK adapter are implemented but not yet compiled or tested against the game. The adapter publishes a generic session presence only; district, quest, vehicle, combat and progression fields require a verified game-state reader. The portable core contains formatting and privacy rules for those future fields.

## Build

Portable tests (no third-party SDK required):

```powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

For the native plugin, obtain the standalone C++ Social SDK from the [Discord Developer Portal](https://discord.com/developers/applications). Extract it into vendor/discord_social_sdk. Configure from a Visual Studio 2022 developer environment:

```powershell
cmake -S . -B build-native -A x64 -DCPRPC_BUILD_PLUGIN=ON -DDISCORD_SDK_ROOT="$PWD/vendor/discord_social_sdk" -DCPRPC_APPLICATION_ID=YOUR_PUBLIC_ID
cmake --build build-native --config Release
cmake --install build-native --config Release --prefix out
```

The supplied Windows x64 release SDK layout matches the build paths above. The archive is not included in this repository. A CPRPC project link button is enabled. To use artwork, register assets named `night_city` and `cprpc` in the Discord application, then add `-DCPRPC_ENABLE_ARTWORK=ON` to the configure command. Without registered assets, leave this option off.

No token or client secret is needed for local Rich Presence. Do not commit the SDK archive or credentials. The install tree places the official SDK runtime next to the game executable; SDK redistribution terms and loader behavior must be checked before release.

See [development notes](docs/development.md).
