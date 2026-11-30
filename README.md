# CPRPC

Native Discord Rich Presence for Cyberpunk 2077.

Target: Cyberpunk 2077 2.50, RED4ext 1.31.1+, Windows x64. No CET dependency. M1 Arc integration is planned and will be optional.

## Development status

0.1.0 was confirmed working in Cyberpunk 2077 2.50 with RED4ext 1.31.1: Discord activity, session timer and plugin unload. 0.2.x adds experimental read-only game-state probes (player attachment, native combat and mounted-vehicle queries), change-driven updates and diagnostics. 0.2.2 fixes the continuous update callback and adds heartbeat diagnostics. The probes require in-game verification. District, wanted level, progression, vehicle names and quest data are not yet wired. No CET or redscript dependency.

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

The supplied Windows x64 release SDK layout matches the build paths. The archive is not included in this repository. A CPRPC project link button is enabled. To use artwork, register assets named `night_city` and `cprpc` in the Discord application, then add `-Artwork` to the PowerShell build command. Without registered assets, leave this option off.

No token or client secret is needed for local Rich Presence. Do not commit the SDK archive or credentials. The install tree places the official SDK runtime next to the game executable; SDK redistribution terms and loader behavior must be checked before release.

See [development notes](docs/development.md).
