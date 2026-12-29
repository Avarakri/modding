# Check what is actually inside a built binary, rather than trusting the copy step.
#
#   .\scripts\verify-dll.ps1                       # checks the installed game binary against the current settings
#   .\scripts\verify-dll.ps1 -Path <dll> -MustNotContain @("old string")
#   .\scripts\verify-dll.ps1 -MustContainFile needles.txt          # one string per line, # starts a comment
#
# The -…File options exist because this shell drops the quotes around a multi-word argument, so a phrase with spaces -
# any log line, which is most of what is worth checking - arrives split into words and binds to the wrong parameter.
# A file of needles is the only reliable way to ask for a sentence.
#
# String literals in a UE binary are UTF-16, so the search decodes the file that way - a byte search for the same
# text finds nothing and is the mistake this script exists to avoid.
param(
    [string]$Path = "C:\Steam\steamapps\common\Satisfactory\FactoryGame\Mods\SaveTheTrees\Binaries\Win64\FactoryGameSteam-SaveTheTrees-Win64-Shipping.dll",
    [string[]]$MustContain = @(
        "SaveTheTrees.PreserveFloraFromExplosions", "SaveTheTrees.PreserveFloraFromVehicles",
        "SaveTheTrees.Explosion.BasicNobelisk", "SaveTheTrees.Explosion.ExplosiveRebar",
        "SaveTheTrees.Explosion.Cluster", "SaveTheTrees.Explosion.Gas",
        "SaveTheTrees.Explosion.Nuke", "SaveTheTrees.Explosion.Shockwave",
        "SaveTheTrees.Vehicle.Tractor", "SaveTheTrees.Vehicle.Explorer", "SaveTheTrees.Vehicle.Truck",
        "SaveTheTrees.Vehicle.FluidTruck", "SaveTheTrees.Vehicle.Golfcart", "SaveTheTrees.Vehicle.Cyberwagon",
        "[STT] Save the Trees loaded"
    ),
    [string[]]$MustNotContain = @( "session setting asset not present", "SaveTheTreesQuiet" ),
    [string]$MustContainFile = "",
    [string]$MustNotContainFile = ""
)
function Read-Needles([string]$file) {
    $lines = @()
    foreach ($line in [IO.File]::ReadAllLines($file)) {
        $t = $line.Trim()
        if ($t -and -not $t.StartsWith("#")) { $lines += $t }
    }
    return $lines
}
if ($MustContainFile) {
    if (-not (Test-Path $MustContainFile)) { Write-Error "not found: $MustContainFile"; exit 2 }
    $MustContain += Read-Needles $MustContainFile
}
if ($MustNotContainFile) {
    if (-not (Test-Path $MustNotContainFile)) { Write-Error "not found: $MustNotContainFile"; exit 2 }
    $MustNotContain += Read-Needles $MustNotContainFile
}
$ErrorActionPreference = "Stop"
if (-not (Test-Path $Path)) { Write-Error "not found: $Path"; exit 2 }
$item = Get-Item $Path
"{0}  {1}B  built {2}" -f $Path, [math]::Round($item.Length), $item.LastWriteTime.ToString("s")
$text = [Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes($Path))
function Count-Of([string]$needle) {
    $count = 0; $at = 0
    while (($at = $text.IndexOf($needle, $at, [StringComparison]::Ordinal)) -ge 0) { $count++; $at += $needle.Length }
    return $count
}
$bad = 0
"--- expected"
foreach ($needle in $MustContain) {
    $found = Count-Of $needle
    "  {0}  {1}" -f ($(if ($found -gt 0) { "ok  " } else { "MISS"; $bad++ })), $needle
}
"--- not expected (older builds)"
foreach ($needle in $MustNotContain) {
    $found = Count-Of $needle
    "  {0}  {1}" -f ($(if ($found -eq 0) { "ok  " } else { "PRESENT ($found)"; $bad++ })), $needle
}
if ($bad -gt 0) { "MISMATCHES: $bad"; exit 1 }
"the binary carries what the source says it should"
