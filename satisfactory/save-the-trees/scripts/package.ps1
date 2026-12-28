# Package the mod the way Alpakit does, headless.
#
#   .\scripts\package.ps1                    # Shipping Steam client only - what you want while testing
#   .\scripts\package.ps1 -Server            # + Windows dedicated server, merged into one upload-ready zip
#   .\scripts\package.ps1 -Linux             # + Linux dedicated server (needs the Cross-Compile Toolchain v25)
#   .\scripts\package.ps1 -Config Development -Target FactoryGameEGS
#
# The Shipping link is worth running even when you only edit code: it is the one build that links against the
# game's own imported library, so a signature that the editor build tolerates and the game would reject shows up
# here as an unresolved external. Two client targets exist - FactoryGameSteam and FactoryGameEGS - matching the
# two stores; the mod's .uplugin and binary names follow whichever is built.
#
# The server flags follow the mod loader's own CI step (SML repo, .github/workflows/build.yml, "Package SML
# Mod"): one PackagePlugin call with -server, -serverconfig and -serverplatform, and -merge so the output is a
# single zip holding every target, which is the file ficsit.app wants uploaded. The server target itself is
# defined in Source/FactoryServer.Target.cs (TargetType.Server, module FactoryDedicatedServer).
#
# NOT WORKING YET, measured 2026-12-29 12:43. With -server, and again with -servertargetname=FactoryServer
# added, UAT exits 0 and stages a WindowsServer package holding only the .uplugin and content paks - no
# Binaries entry - and no FactoryServer tree appears under Intermediate\Build\Win64 at all (the only target
# trees there are FactoryEditor, FactoryGameEGS, FactoryGameSteam, UnrealEditor, x64). So UBT never compiled
# the module for a server target: -server makes the gap visible, it does not prove server support. Task 7.4 in
# openspec/ records what to try next - SML's CI also passes -installed, which our call omits, or compile the
# server target directly with Build.bat FactoryServer ... -modules=SaveTheTrees. The client path is unchanged.
#
# Linux needs Epic's Cross-Compile Toolchain v25 (clang-18.1.0); Windows Server needs nothing extra. As of
# 2026-12-29 no such toolchain is installed here - there is no C:\Program Files\Epic Cross Compiler.
param(
    [string]$SmlRoot = "C:\Source\SatisfactoryModLoader",
    [string]$Engine  = "C:\Applications\Unreal Engine - CSS",
    [string]$ModName = "SaveTheTrees",
    [string]$Target  = "FactoryGameSteam",
    [string]$Config  = "Shipping",
    [string]$ClientPlatform = "Win64",
    [switch]$Server,
    [switch]$Linux
)
$ErrorActionPreference = "Stop"
$uproject = Join-Path $SmlRoot "FactoryGame.uproject"
$uat      = Join-Path $Engine "Engine\Build\BatchFiles\RunUAT.bat"
foreach ($p in @($uproject, $uat)) { if (-not (Test-Path $p)) { Write-Error "not found: $p"; exit 2 } }

$uatArgs = @(
    "-ScriptsForProject=$uproject", "PackagePlugin", "-project=$uproject", "-DLCName=$ModName",
    "-utf8output", "-build", "-target=$Target", "-clientconfig=$Config", "-platform=$ClientPlatform",
    "-nocompileeditor"
)
if ($Linux) { $Server = $true }
if ($Server) {
    $serverPlatforms = if ($Linux) { "Win64+Linux" } else { "Win64" }
    $uatArgs += @("-server", "-serverconfig=$Config", "-serverplatform=$serverPlatforms", "-merge")
    Write-Host ("targets: client {0} + server {1}" -f $ClientPlatform, $serverPlatforms)
} else {
    Write-Host ("targets: client {0} only" -f $ClientPlatform)
}

& $uat @uatArgs
$code = $LASTEXITCODE
Write-Host "uat exit code: $code"

$outDir = Join-Path $SmlRoot "Saved\ArchivedPlugins\$ModName"
if (Test-Path $outDir) {
    Get-ChildItem $outDir -Filter *.zip | Sort-Object Length -Descending | ForEach-Object {
        Write-Host ("staged {0}  {1}  {2}" -f [math]::Round($_.Length), $_.LastWriteTime.ToString("s"), $_.FullName)
    }
} else {
    Write-Host "no archive directory: $outDir"
}
exit $code
