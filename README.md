# CPRPC

Native Discord Rich Presence for Cyberpunk 2077.

Version 1.0.1 · Cyberpunk 2077 2.50 · Windows x64

## Requirements

- Cyberpunk 2077 2.50
- RED4ext 1.31.1+
- M1 Arc 1.1.0 (optional, for in-game configuration)

## Features

- Live district and subdistrict, vehicle, combat and NCPD/MaxTac pursuit activity.
- Radio stations and current tracks, including Radioport and custom radio stations.
- Character level, Street Cred and life path.
- Tracked quest titles (opt-in to avoid spoilers).
- Immersive, Minimal and Detailed styles; session timer and privacy settings.

- Emoji-rich presence and built-in translations for all 19 official text languages. CPRPC follows the saved Subtitles setting, then OnScreen, then English. Localized game-provided names continue using the game's own resolver and may follow OnScreen if the two preferences differ.
- Separately marked district and subdistrict; RTTI-based car, motorcycle and AV detection. Supercar/off-road icons are reserved for a future reliable class source, not guessed from localized names.

## Updating from 1.0.0

Close the game and extract the complete updated package, overwriting `CPRPC.dll` and CPRPC's own `mod.json` and `settings.json`. M1 Arc itself remains at 1.1.0 and the Discord runtime is unchanged. Existing setting IDs are preserved. The default application ID is now the official Cyberpunk 2077 Discord application ID (`787443973538971748`). Rebuilding the DLL still requires the existing Discord SDK.

## Installation

Download the release ZIP from [Nexus Mods](https://www.nexusmods.com/cyberpunk2077/mods/40154) or GitHub Releases when available. With the game closed, extract the game-relative folders into the Cyberpunk 2077 installation directory.

## Development status

Gameplay readers and M1 Arc integration have been tested during 0.5.x development. Missing values are omitted. The 1.0.1 package still needs a clean native build and smoke test. See [verified script signatures](docs/game-api.md).

## M1 Arc 1.1.0 (optional)

CPRPC includes a data-only settings manifest for M1 Arc 1.1.0. The native plugin dynamically resolves the existing global RTTI API. Without the matching framework or registered manifest, CPRPC uses immersive defaults. General, Appearance and Privacy tabs control the active presence. New Appearance controls: Show emojis, Rich Presence language (Automatic or one of 19 languages), and Show vehicle category icon. New Privacy controls: Show subdistrict and Show activity status (also hides wanted level when off). Existing 1.0.0 manifests remain usable with defaults for missing new controls. Changes are polled every two seconds; Discord sends remain limited to once every 15 seconds except clearing when disabled. M1 Arc's existing diagnostics viewer receives connection and failure messages. Immersive (default) shows one prioritized activity and one location line, using a conservative 34-display-cell budget with UTF-8-safe ellipses for long names. Pursuit and combat override radio; radio overrides vehicle, then tracked quest, then character/free-roam information. Minimal displays one activity label only; Detailed keeps extra enabled information. Discord controls the actual rendered width, so clipping can still vary by client. No simulated marquee or additional publishing traffic. Quest titles are off by default to avoid spoilers.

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
5. Copy the contents of `out/build/windows-x64-release/package/Release/` into the Cyberpunk 2077 game root. This directory contains both DLLs, the license notices and the updated CPRPC M1 Arc JSON files. Build All refreshes the manifest even when the native DLL does not need recompiling. No script is necessary.

The Windows native preset explicitly enables the DLL. If CMake cannot locate the SDK, check that `vendor/include/discordpp.h` exists and the other SDK files are placed alongside it in their documented subdirectories.

### Optional PowerShell packaging

From PowerShell in the repository root:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\build.ps1
```

The script compiles the plugin, runs tests and packages a local development ZIP at `out/CPRPC-dev.zip`. The official Cyberpunk 2077 Discord application ID (`787443973538971748`) is configured automatically. For a different application, configure CMake manually with `-DCPRPC_APPLICATION_ID=YOUR_PUBLIC_ID` (without the preset or by explicitly overriding its value).

The supplied Windows x64 release SDK layout matches the build paths. The archive is not included in this repository. The M1 Arc header links to [CPRPC on Nexus Mods](https://www.nexusmods.com/cyberpunk2077/mods/40154). Custom artwork requires an application you control with registered assets named `night_city` and `cprpc`; leave artwork disabled for the official game ID.

No token or client secret is needed for local Rich Presence. Do not commit the SDK archive or credentials. The install tree places the official SDK runtime next to the game executable; SDK redistribution terms and loader behavior must be checked before release.

See [development notes](docs/development.md).

