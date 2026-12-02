param(
    [switch]$Artwork
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$Sdk = $null
$Required = @('include/discordpp.h','include/cdiscord.h','lib/release/discord_partner_sdk.lib','bin/release/discord_partner_sdk.dll','License-Notices.txt')
foreach ($Candidate in @((Join-Path $Root 'vendor'), (Join-Path $Root 'vendor/discord_social_sdk'))) {
    $Missing = @($Required | Where-Object { -not (Test-Path -LiteralPath (Join-Path $Candidate $_) -PathType Leaf) })
    if ($Missing.Count -eq 0) { $Sdk = $Candidate; break }
}
if (-not $Sdk) { throw 'No complete Discord SDK found in vendor/ or vendor/discord_social_sdk/. Check include, lib/release, bin/release and License-Notices.txt.' }
$Build = Join-Path $Root 'build-native'
$Stage = Join-Path $Root 'out/CPRPC'
$Zip = Join-Path $Root 'out/CPRPC-dev.zip'

function Invoke-CMake {
    & cmake @args
    if ($LASTEXITCODE -ne 0) { throw "CMake failed ($LASTEXITCODE)." }
}
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    throw 'Install CMake and Visual Studio 2022 Build Tools (Desktop development with C++).'
}
foreach ($File in @('include/discordpp.h','include/cdiscord.h','lib/release/discord_partner_sdk.lib','bin/release/discord_partner_sdk.dll','License-Notices.txt')) {
    if (-not (Test-Path -LiteralPath (Join-Path $Sdk $File) -PathType Leaf)) {
        throw "Missing SDK file: $File. Place the SDK and license notices in $Sdk."
    }
}
$ArtworkValue = if ($Artwork) { 'ON' } else { 'OFF' }
Invoke-CMake -S $Root -B $Build -G 'Visual Studio 17 2022' -A x64 '-DCPRPC_BUILD_PLUGIN=ON' "-DDISCORD_SDK_ROOT=$Sdk" "-DCPRPC_ENABLE_ARTWORK=$ArtworkValue" '-DCPRPC_APPLICATION_ID=787443973538971748'
Invoke-CMake --build $Build --config Release --parallel
& ctest --test-dir $Build -C Release --output-on-failure
if ($LASTEXITCODE -ne 0) { throw 'CPRPC tests failed.' }
if (Test-Path -LiteralPath $Stage) { Remove-Item -LiteralPath $Stage -Recurse -Force }
Invoke-CMake --install $Build --config Release --prefix $Stage
foreach ($File in @('red4ext/plugins/CPRPC/CPRPC.dll','bin/x64/discord_partner_sdk.dll','red4ext/plugins/CPRPC/Discord-License-Notices.txt','red4ext/plugins/m1arc/mods/m1nsook.cprpc/mod.json','red4ext/plugins/m1arc/mods/m1nsook.cprpc/settings.json')) {
    if (-not (Test-Path -LiteralPath (Join-Path $Stage $File) -PathType Leaf)) {
        throw "Missing packaged file: $File"
    }
}
Compress-Archive -Path "$Stage/*" -DestinationPath $Zip -Force
Write-Host "Local development package: $Zip"
