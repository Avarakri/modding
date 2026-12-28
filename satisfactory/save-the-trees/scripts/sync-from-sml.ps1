# Copy the mod's source out of the SML checkout and back into this repository.
#
#   .\scripts\sync-from-sml.ps1
#
# A Satisfactory mod has to live inside an SML checkout to compile (Mods\SaveTheTrees), so the copy that builds and
# the copy that is versioned are necessarily different files. This keeps them identical in one command: run it after
# any code change, before committing. It copies source only - Binaries, Intermediate and Saved stay in the checkout.
param(
    [string]$SmlRoot = "C:\Source\SatisfactoryModLoader",
    [string]$ModName = "SaveTheTrees"
)
$ErrorActionPreference = "Stop"
$here    = Split-Path -Parent $PSScriptRoot          # .../satisfactory/<mod>
$source  = Join-Path $SmlRoot "Mods\$ModName"
$plugin  = Join-Path $source "$ModName.uplugin"
if (-not (Test-Path $plugin)) { Write-Error "no plugin at $plugin"; exit 2 }

& robocopy (Join-Path $source "Source") "$here\mod\Source" /E /NFL /NDL /NJH /NP | Select-Object -Last 3
Copy-Item $plugin "$here\mod\$ModName.uplugin" -Force
"mirrored $source\Source and $ModName.uplugin into $here\mod"
Get-ChildItem "$here\mod" -Recurse -File | ForEach-Object {
    "  $([math]::Round($_.Length))B  $($_.LastWriteTime.ToString('MM-dd HH:mm'))  $($_.FullName.Substring($here.Length+1))" }
