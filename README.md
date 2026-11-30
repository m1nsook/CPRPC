# CPRPC

Native Discord Rich Presence for Cyberpunk 2077.

Target: Cyberpunk 2077 2.50, RED4ext 1.31.1+, Windows x64.  M1 Arc integration is planned and will be optional.

## Development status

0.2.2 was confirmed in-game on Cyberpunk 2077 2.50: continuous player, mounted and driver detection and Discord updates. 0.3.0 added vehicle display names, combat, wanted level, district/subdistrict, level, Street Cred and life path, derived from the supplied game script signatures. The new readers require native and in-game verification; missing values are omitted.  See [verified script signatures](docs/game-api.md).

## M1 Arc 1.1.0 (optional)

CPRPC includes a data-only settings manifest for M1 Arc 1.1.0. The native plugin dynamically resolves the existing global RTTI API. Without the matching framework or registered manifest, CPRPC uses immersive defaults. General, Appearance and Privacy tabs control the active presence. Changes are polled every two seconds; Discord sends remain limited to once every 15 seconds except clearing when disabled. M1 Arc's existing diagnostics viewer receives connection and failure messages. Minimal hides character and location details; Detailed includes all enabled character stats. 0.5.0 adds district resolution fallbacks, vehicle radio and Radioport station/track detection, and opt-in tracked quest titles. Vehicle radio, Radioport, station and track names confirmed in 0.5.0. 0.5.1 adds verified district enum fallback and quest chain/title diagnostics; these fixes require game testing.

## Build

Portable tests (no third-party SDK required):

```powershell
cmake -S . -B build -DCPRPC_BUILD_PLUGIN=OFF
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

For the native plugin, install Visual Studio 2022 Build Tools (Desktop development with C++), Git and CMake. Obtain the standalone C++ Social SDK from the [Discord Developer Portal](https://discord.com/developers/applications). Extract the Windows x64 release SDK directly into `vendor/` and copy its `License-Notices.txt` there. The nested `vendor/discord_social_sdk/` layout also works.

### Visual Studio 2022 (recommended)

1. Open the repository using **File > Open > Folder**.
2. Select the **CPRPC Windows x64 Release** configure preset.
3. Choose **Project > Delete Cache and Reconfigure** if you previously configured a core-only build.
4. Choose **Build > Build All**.
5. Copy the contents of `out/build/windows-x64-release/package/Release/` into the Cyberpunk 2077 game root. This directory contains both DLLs and the license notices. No script is necessary.

The Windows native preset explicitly enables the DLL. If CMake cannot locate the SDK, check that `vendor/include/discordpp.h` exists and the other SDK files are placed alongside it in their documented subdirectories.

### Optional PowerShell packaging

From PowerShell in the repository root:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
```

The script compiles the plugin, runs tests and packages a local development ZIP at `out/CPRPC-dev.zip`. The public CPRPC application ID is configured automatically. For a different application, configure CMake manually with `-DCPRPC_APPLICATION_ID=YOUR_PUBLIC_ID`.

The supplied Windows x64 release SDK layout matches the build paths. The archive is not included in this repository. The optional Discord activity button links to [CPRPC on Nexus Mods](https://www.nexusmods.com/cyberpunk2077/mods/40154). The M1 Arc header has its own Nexus Mods project link. To use artwork, register assets named `night_city` and `cprpc` in the Discord application, then add `-Artwork` to the PowerShell build command. Without registered assets, leave this option off.

No token or client secret is needed for local Rich Presence. Do not commit the SDK archive or credentials. The install tree places the official SDK runtime next to the game executable; SDK redistribution terms and loader behavior must be checked before release.

See [development notes](docs/development.md).

0.5.2: resolve tracked journal titles through the game's String localization API. 0.5.1 confirmed district/subdistrict detection, journal traversal, and settings; title localization still requires runtime confirmation.
