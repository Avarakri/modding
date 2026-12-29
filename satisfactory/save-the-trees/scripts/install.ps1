# Put the packaged mod into a game or a dedicated server so the next launch loads it.
#
#   .\scripts\install.ps1                                              # client, into the installed game
#   .\scripts\install.ps1 -Target WindowsServer `
#       -GameMods "C:\Steam\steamapps\common\SatisfactoryDedicatedServer\FactoryGame\Mods"   # into a dedicated server
#
# Which half of the package goes in is not a style question: the mod's module binary is named after the target the
# program was built from, so a client binary does not load on a server and vice versa. Verified on this machine from
# the dedicated server's own files - FactoryGame\Binaries\Win64 holds FactoryServer-FactoryGame-Win64-Shipping.dll
# and FactoryServer-Win64-Shipping.modules - so a Windows dedicated server wants the WindowsServer half, whose
# module is FactoryServer-<Mod>-Win64-Shipping.dll. The mod loader's warning about not copying a client Mods folder
# onto a server is the same point.
#
# Both the mod and SML have to be installed for the target you are running. This script installs one mod and then
# reports on SML rather than installing it for you.
param(
    [string]$SmlRoot = "C:\Source\SatisfactoryModLoader",
    [string]$GameMods = "C:\Steam\steamapps\common\Satisfactory\FactoryGame\Mods",
    [string]$ModName  = "SaveTheTrees",
    [ValidateSet("Windows", "WindowsServer", "LinuxServer")]
    [string]$Target   = "Windows",
    [string]$Stage    = "$env:TEMP\stt-stage"
)
$ErrorActionPreference = "Stop"
$archive = Join-Path $SmlRoot "Saved\ArchivedPlugins\$ModName"
# Prefer the per-target archive; fall back to pulling the target out of the merged one, which is what the repository
# publishes and what a download from ficsit.app looks like.
$zip = Join-Path $archive "$ModName-$Target.zip"
$subtree = $null
if (-not (Test-Path $zip)) {
    $merged = Join-Path $archive "$ModName.zip"
    if (-not (Test-Path $merged)) {
        Write-Error "no package built yet in $archive (run scripts\package.ps1 -Server first)"; exit 2
    }
    $zip = $merged
    $subtree = $Target
    Write-Host ("using the merged package, target subfolder {0}" -f $Target)
}

Add-Type -AssemblyName System.IO.Compression.FileSystem
if (Test-Path $Stage) { Remove-Item -Recurse -Force $Stage }
New-Item -ItemType Directory -Force -Path $Stage | Out-Null
[System.IO.Compression.ZipFile]::ExtractToDirectory($zip, $Stage)
$source = if ($subtree) { Join-Path $Stage $subtree } else { $Stage }
if (-not (Test-Path $source)) { Write-Error "the package has no $subtree folder"; exit 2 }

$destination = Join-Path $GameMods $ModName
# /MIR, because a module left over from another target would be loaded and fail, which is a confusing way to learn it.
& robocopy $source $destination /MIR /NFL /NDL /NJH /NP | Select-Object -Last 4
Remove-Item -Recurse -Force $Stage

Write-Host "installed files in $destination"
Get-ChildItem $destination -Recurse -File | ForEach-Object {
    Write-Host ("  {0}B  {1}" -f [math]::Round($_.Length), $_.FullName.Substring($GameMods.Length + 1)) }

# The one failure this script can cause on its own: an installed module for the wrong target.
$expect = if ($Target -eq "LinuxServer") { "libFactoryServer-$ModName-Linux-Shipping.so" }
          else { "FactoryServer" }
$binDir = Join-Path $destination "Binaries\$(if ($Target -eq 'LinuxServer') { 'Linux' } else { 'Win64' })"
if ($Target -ne "LinuxServer") {
    $module = Get-ChildItem $binDir -Filter "*-$ModName-Win64-Shipping.dll" -ErrorAction SilentlyContinue |
        Select-Object -First 1
    if ($module) { Write-Host ("module for this target: {0}" -f $module.Name) }
    else { Write-Host ("no {0} module installed - the program will not load this mod" -f $expect) }
}

$smlUplugin = Join-Path $GameMods "SML\SML.uplugin"
if (Test-Path $smlUplugin) {
    $version = (Get-Content $smlUplugin -Raw | ConvertFrom-Json).SemVersion
    Write-Host "SML present: SemVersion $version"
    $smlBin = Join-Path $GameMods "SML\Binaries\$(if ($Target -eq 'LinuxServer') { 'Linux' } else { 'Win64' })"
    $smlModule = Get-ChildItem $smlBin -Filter '*.dll' -ErrorAction SilentlyContinue
    if ($Target -eq "LinuxServer") { $smlModule = Get-ChildItem $smlBin -Filter '*.so' -ErrorAction SilentlyContinue }
    if ($smlModule) { $smlModule | ForEach-Object { Write-Host ("  SML module: " + $_.Name) } }
    else { Write-Host ("SML has no module for {0} - this mod will not load on that target" -f $Target) }
} else {
    Write-Host "SML is NOT installed here - this mod will not load without it."
}
