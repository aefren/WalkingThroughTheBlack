# Walking Through the Black - shared helpers for the tools in this folder.
# Windows PowerShell 5.1 (ships with Windows); no pwsh required.
#
# Dot-source it:  . "$PSScriptRoot\_kenshi.ps1"

$ErrorActionPreference = 'Stop'

$Script:ModName    = 'WalkingThroughTheBlack'
$Script:SteamAppId = '233860'
$Script:GameExeRel = 'kenshi_x64.exe'

function Write-Ok   { param([string]$m) Write-Host "[OK] $m" }
function Write-Warn { param([string]$m) Write-Host "[WARNING] $m" }
function Write-Err  { param([string]$m) Write-Host "[ERROR] $m" }
function Write-Step { param([string]$m) Write-Host "  $m" }

# Locate the Steam copy of Kenshi by walking Steam's own library list, so a game
# on a second disk is found too. Returns the folder, or $null.
function Find-GameFolder {
    $libraries = @()

    $steam = $null
    try { $steam = (Get-ItemProperty 'HKCU:\Software\Valve\Steam' -Name SteamPath -EA Stop).SteamPath } catch {}
    if (-not $steam) {
        try { $steam = (Get-ItemProperty 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam' -Name InstallPath -EA Stop).InstallPath } catch {}
    }
    if ($steam) {
        $libraries += $steam
        $vdf = Join-Path $steam 'steamapps\libraryfolders.vdf'
        if (Test-Path -LiteralPath $vdf) {
            foreach ($line in (Select-String -LiteralPath $vdf -Pattern '"path"\s+"([^"]+)"' -AllMatches)) {
                foreach ($m in $line.Matches) { $libraries += ($m.Groups[1].Value -replace '\\\\', '\') }
            }
        }
    }
    $libraries += 'C:\Program Files (x86)\Steam'
    $libraries += 'C:\Steam'

    foreach ($lib in ($libraries | Select-Object -Unique)) {
        if (-not $lib) { continue }
        $game = Join-Path $lib 'steamapps\common\Kenshi'
        if (Test-Path -LiteralPath (Join-Path $game $Script:GameExeRel)) { return $game }
    }
    return $null
}

function Resolve-GameFolder {
    $game = Find-GameFolder
    if (-not $game) { throw "Kenshi not found in any Steam library. Nothing was changed." }
    return $game
}

# Kenshi's layout files write numbers as "0.706771". Parsing those with the
# current culture on a Spanish or German machine silently yields 706771 -- the
# comma is the decimal separator there. Always invariant.
function ConvertTo-Double {
    param([string]$Text)
    return [double]::Parse($Text, [Globalization.CultureInfo]::InvariantCulture)
}
