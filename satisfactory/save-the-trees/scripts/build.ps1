# Build the mod from inside an SML checkout.
#
#   .\scripts\build.ps1                 # editor target, what the IDE would do
#   .\scripts\build.ps1 -Target FactoryGameSteam -Config Shipping
#
# The engine is Satisfactory's own custom Unreal Engine build (5.6.1-CSS), not the Epic launcher's: the mod is
# compiled against the game's headers, and a mismatch shows up as unresolved externals at link time, not as a
# compile error. Pass -Engine if yours is somewhere else.
#
# -NoUBA and -MaxParallelActions are there because this build runs on a machine with a large model resident:
# Unreal Build Tool's distributed executor refuses to start actions under that pressure, and more than four cl.exe
# processes hit C1060 "compiler is out of heap space". Both are harmless on a roomier machine, and the same
# settings are in scripts\BuildConfiguration.xml if you would rather set them once (copy that file to
# <SML>\Saved\UnrealBuildTool\BuildConfiguration.xml).
param(
    [string]$SmlRoot  = "C:\Source\SatisfactoryModLoader",
    [string]$Engine   = "C:\Applications\Unreal Engine - CSS",
    [string]$Target   = "FactoryEditor",
    [string]$Config   = "Development",
    [int]$MaxParallelActions = 4
)
$ErrorActionPreference = "Stop"
$uproject = Join-Path $SmlRoot "FactoryGame.uproject"
$buildBat = Join-Path $Engine "Engine\Build\BatchFiles\Build.bat"
foreach ($p in @($uproject, $buildBat)) {
    if (-not (Test-Path $p)) { Write-Error "not found: $p"; exit 2 }
}
Write-Host "building $Target Win64 $Config for $uproject"
& $buildBat $Target Win64 $Config "-project=$uproject" -WaitMutex -NoUBA "-MaxParallelActions=$MaxParallelActions"
Write-Host "build exit code: $LASTEXITCODE"
exit $LASTEXITCODE
