# Package the mod the way Alpakit does, headless: compile the game target and cook the plugin into
# <SML>\Saved\ArchivedPlugins\SaveTheTrees\SaveTheTrees-Windows.zip.
#
#   .\scripts\package.ps1                # Shipping, the Steam game target
#   .\scripts\package.ps1 -Config Development -Target FactoryGameEGS
#
# The Shipping link is worth running even when you only edit code: it is the one build that links against the
# game's own imported library, so a signature that the editor build tolerates and the game would reject shows up
# here as an unresolved external. Two game targets exist - FactoryGameSteam and FactoryGameEGS - matching the two
# stores; the mod's .uplugin and binary names follow whichever is built.
param(
    [string]$SmlRoot = "C:\Source\SatisfactoryModLoader",
    [string]$Engine  = "C:\Applications\Unreal Engine - CSS",
    [string]$ModName = "SaveTheTrees",
    [string]$Target  = "FactoryGameSteam",
    [string]$Config  = "Shipping"
)
$ErrorActionPreference = "Stop"
$uproject = Join-Path $SmlRoot "FactoryGame.uproject"
$uat      = Join-Path $Engine "Engine\Build\BatchFiles\RunUAT.bat"
foreach ($p in @($uproject, $uat)) { if (-not (Test-Path $p)) { Write-Error "not found: $p"; exit 2 } }
& $uat "-ScriptsForProject=$uproject" PackagePlugin "-project=$uproject" "-DLCName=$ModName" `
    -utf8output -build "-target=$Target" "-clientconfig=$Config" -platform=Win64 -nocompileeditor
Write-Host "uat exit code: $LASTEXITCODE"
$zip = Join-Path $SmlRoot "Saved\ArchivedPlugins\$ModName\$ModName-Windows.zip"
if (Test-Path $zip) {
    $i = Get-Item $zip
    Write-Host ("staged {0}  {1}  {2}" -f [math]::Round($i.Length), $i.LastWriteTime.ToString("s"), $zip)
}
exit $LASTEXITCODE
