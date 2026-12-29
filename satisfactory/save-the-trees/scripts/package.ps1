# Package the mod the way Alpakit does, headless.
#
#   .\scripts\package.ps1                # Shipping, client targets only - what you want while testing
#   .\scripts\package.ps1 -Server        # + Windows dedicated server, merged into one upload-ready zip
#   .\scripts\package.ps1 -Linux         # + Linux dedicated server (needs the Cross-Compile Toolchain v25)
#   .\scripts\package.ps1 -Config Development -ClientTarget FactoryGameEGS
#
# The Shipping link is worth running even when you only edit code: it is the one build that links against the
# game's own imported library, so a signature that the editor build tolerates and the game would reject shows up
# here as an unresolved external.
#
# WHAT THE TARGET FLAGS MEAN, measured on 2026-12-29 rather than guessed:
# Naming a single game target with -target pins the build to it. A -verbose run showed exactly one
# UnrealBuildTool call, for the target named, and the -server flags then staged a WindowsServer package holding
# only content - no Binaries entry - while a FactoryServer target was compiled fine when asked for directly with
# Build.bat. So the code always compiled for a server; the packaging was never asking for it.
# Dropping -target and following the mod loader's CI step instead (SML repo, .github/workflows/build.yml,
# "Package SML Mod" - it passes -installed) makes AutomationTool discover the targets itself, and that produced
# the whole release set: Windows/ with BOTH FactoryGameSteam and FactoryGameEGS client binaries, and
# WindowsServer/ with FactoryServer-SaveTheTrees-Win64-Shipping.dll plus its .modules and cooked content.
# Hence: -Server and -Linux omit the target name on purpose; -Target is only passed for a single-target client
# run, which is quicker while iterating but is not an uploadable package.
#
# The merged <ModReference>.zip is the file ficsit.app wants; it holds Windows, WindowsServer and LinuxServer
# folders at its root. The toolchain for Linux is Epic's Cross-Compile Toolchain v25 (clang-18.1.0); this
# machine has it at C:\Applications\UnrealToolchains\v25_clang-18.1.0-rockylinux8 and a machine-level
# LINUX_MULTIARCH_ROOT pointing there, which a long-lived shell may not have inherited - this script picks it up
# from the registry so a Linux run does not fail for that reason alone.
param(
    [string]$SmlRoot = "C:\Source\SatisfactoryModLoader",
    [string]$Engine  = "C:\Applications\Unreal Engine - CSS",
    [string]$ModName = "SaveTheTrees",
    [string]$ClientTarget = "FactoryGameSteam",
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
    "-utf8output", "-build", "-clientconfig=$Config", "-platform=$ClientPlatform", "-nocompileeditor",
    "-installed"
)
if ($Linux) { $Server = $true }
if ($Server) {
    $serverPlatforms = if ($Linux) { "Win64+Linux" } else { "Win64" }
    $uatArgs += @("-server", "-serverconfig=$Config", "-serverplatform=$serverPlatforms", "-merge")
    Write-Host ("targets: all game targets on {0} + servers on {1} (no -target, deliberately)" -f $ClientPlatform, $serverPlatforms)
    if ($Linux) {
        if (-not $env:LINUX_MULTIARCH_ROOT) {
            $root = [Environment]::GetEnvironmentVariable("LINUX_MULTIARCH_ROOT", "Machine")
            if ($root) { $env:LINUX_MULTIARCH_ROOT = $root; Write-Host ("took LINUX_MULTIARCH_ROOT from the machine environment: {0}" -f $root) }
            else { Write-Error "LINUX_MULTIARCH_ROOT is not set anywhere - the Cross-Compile Toolchain is not installed or not registered"; exit 2 }
        }
        Write-Host ("linux toolchain: {0}" -f $env:LINUX_MULTIARCH_ROOT)
    }
} else {
    $uatArgs += "-target=$ClientTarget"
    Write-Host ("target: {0} on {1} only - not an uploadable package" -f $ClientTarget, $ClientPlatform)
}

& $uat @uatArgs
$code = $LASTEXITCODE
Write-Host "uat exit code: $code"

$outDir = Join-Path $SmlRoot "Saved\ArchivedPlugins\$ModName"
if ($code -ne 0) {
    # UAT leaves the previous packages in place, so a failed build otherwise prints a confident listing of zips that
    # do not contain this build. Say which is which before listing them.
    Write-Host ("BUILD FAILED (exit {0}) - the packages below are from an earlier build, not this one" -f $code)
}
if (Test-Path $outDir) {
    Get-ChildItem $outDir -Filter *.zip | Sort-Object Length -Descending | ForEach-Object {
        Write-Host ("staged {0}  {1}  {2}" -f [math]::Round($_.Length), $_.LastWriteTime.ToString("s"), $_.FullName)
    }
    # What actually went into each package, because a package that "succeeded" with no Binaries entry is the
    # failure mode this script has already been bitten by once.
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    foreach ($z in Get-ChildItem $outDir -Filter *.zip) {
        $a = [IO.Compression.ZipFile]::OpenRead($z.FullName)
        $a.Entries | Where-Object { $_.FullName -like '*Binaries*' } | ForEach-Object {
            Write-Host ("  {0} :: {1}" -f $z.Name, $_.FullName)
        }
        $a.Dispose()
    }
} else {
    Write-Host "no archive directory: $outDir"
}
exit $code
