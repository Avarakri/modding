# Put the packaged mod into the game so the next launch loads it.
#
#   .\scripts\install.ps1
#
# This writes into the game install (FactoryGame\Mods\SaveTheTrees) and touches nothing else there. The game also
# needs SML itself in FactoryGame\Mods\SML - the official release, not the source checkout - and this script checks
# for it and says so rather than installing it for you.
param(
    [string]$SmlRoot = "C:\Source\SatisfactoryModLoader",
    [string]$GameMods = "C:\Steam\steamapps\common\Satisfactory\FactoryGame\Mods",
    [string]$ModName  = "SaveTheTrees",
    [string]$Stage    = "$env:TEMP\stt-stage"
)
$ErrorActionPreference = "Stop"
$zip = Join-Path $SmlRoot "Saved\ArchivedPlugins\$ModName\$ModName-Windows.zip"
if (-not (Test-Path $zip)) { Write-Error "no package built yet: $zip (run scripts\package.ps1 first)"; exit 2 }

Add-Type -AssemblyName System.IO.Compression.FileSystem
if (Test-Path $Stage) { Remove-Item -Recurse -Force $Stage }
New-Item -ItemType Directory -Force -Path $Stage | Out-Null
[System.IO.Compression.ZipFile]::ExtractToDirectory($zip, $Stage)
$destination = Join-Path $GameMods $ModName
& robocopy $Stage $destination /E /NFL /NDL /NJH /NP | Select-Object -Last 4
Remove-Item -Recurse -Force $Stage

"installed files in $destination"
Get-ChildItem $destination -Recurse -File | ForEach-Object {
    "  $([math]::Round($_.Length))B  $($_.FullName.Substring($GameMods.Length+1))" }

# SML is a separate download; only report on it.
$sml = Join-Path $GameMods "SML\SML.uplugin"
if (Test-Path $sml) {
    $version = (Get-Content $sml -Raw | ConvertFrom-Json).SemVersion
    "SML present in the game: SemVersion $version"
} else {
    "SML is NOT installed in the game - this mod will not load without it."
}
