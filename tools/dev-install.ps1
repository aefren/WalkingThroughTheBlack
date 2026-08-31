# Walking Through the Black - development install.
#
# Copies the built plugin into the Steam copy of Kenshi and enables it.
# This script and dev-uninstall.ps1 are the ONLY sanctioned way of touching the
# game folder (see CLAUDE.md). Windows PowerShell 5.1; no pwsh required.
#
# Everything it writes lives in mods\WalkingThroughTheBlack\, except one line
# appended to data\mods.cfg -- backed up first, and only if not already there.
# The Plugins_x64.cfg line belongs to RE_Kenshi's own installer; not touched here.

$ErrorActionPreference = 'Stop'

$ModName = 'WalkingThroughTheBlack'
$Repo    = Split-Path $PSScriptRoot -Parent

function Write-Ok   { param([string]$m) Write-Host "[OK] $m" }
function Write-Warn { param([string]$m) Write-Host "[WARNING] $m" }
function Write-Err  { param([string]$m) Write-Host "[ERROR] $m" }

# Same lookup as the release installer: Steam's own library list, then defaults.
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
    foreach ($lib in ($libraries | Select-Object -Unique)) {
        if (-not $lib) { continue }
        $game = Join-Path $lib 'steamapps\common\Kenshi'
        if (Test-Path -LiteralPath (Join-Path $game 'kenshi_x64.exe')) { return $game }
    }
    return $null
}

try {
    Write-Host "=== Walking Through the Black - dev install ==="
    Write-Host ""

    # Nothing is written until every input has been checked.
    $dll = Join-Path $Repo 'build\x64\Release\WalkingThroughTheBlack.dll'
    if (-not (Test-Path -LiteralPath $dll)) {
        throw "Plugin not built. Expected: $dll`nBuild it first (Release|x64)."
    }

    $payload = @(
        @{ From = $dll;                                              To = "$ModName.dll" },
        @{ From = (Join-Path $Repo "mod\$ModName.mod");              To = "$ModName.mod" },
        @{ From = (Join-Path $Repo 'mod\RE_Kenshi.json');            To = 'RE_Kenshi.json' },
        @{ From = (Join-Path $Repo 'plugin\Tolk.dll');               To = 'Tolk.dll' },
        @{ From = (Join-Path $Repo 'plugin\nvdaControllerClient64.dll'); To = 'nvdaControllerClient64.dll' }
    )
    foreach ($item in $payload) {
        if (-not (Test-Path -LiteralPath $item.From)) { throw ("Missing file: " + $item.From) }
    }

    $game = Find-GameFolder
    if (-not $game) { throw "Kenshi not found in any Steam library. Nothing was changed." }
    Write-Ok "Found the game at: $game"

    $data = Join-Path $game 'data'
    if (-not (Test-Path -LiteralPath $data)) { throw "The game folder has no 'data' subfolder: $data" }

    # 1. The mod folder.
    $target = Join-Path $game "mods\$ModName"
    if (-not (Test-Path -LiteralPath $target)) {
        New-Item -ItemType Directory -Path $target -Force | Out-Null
    }
    foreach ($item in $payload) {
        Copy-Item -LiteralPath $item.From -Destination (Join-Path $target $item.To) -Force
    }
    Write-Ok "Installed $($payload.Count) files into mods\$ModName\."

    # 2. Enable it. Kenshi's own Mods tab lives in a pre-game launcher that may
    #    not be readable with a screen reader, so we never make the player go
    #    there: mods.cfg is plain text, one <name>.mod per line, order = load
    #    order. Ours is code-only, so the end of the list is fine.
    $cfg  = Join-Path $data 'mods.cfg'
    $line = "$ModName.mod"
    $lines = @()
    if (Test-Path -LiteralPath $cfg) {
        $backup = Join-Path $data 'mods.cfg.wttb.bak'
        if (-not (Test-Path -LiteralPath $backup)) {
            Copy-Item -LiteralPath $cfg -Destination $backup -Force
            Write-Ok "Backed up mods.cfg to mods.cfg.wttb.bak."
        }
        $lines = @(Get-Content -LiteralPath $cfg | Where-Object { $_.Trim() -ne '' })
    }

    if ($lines -contains $line) {
        Write-Ok "Already enabled in mods.cfg; left as it is."
    }
    else {
        Set-Content -LiteralPath $cfg -Value ($lines + $line) -Encoding ASCII
        Write-Ok "Enabled $line in mods.cfg."
    }

    # 3. RE_Kenshi has to be there or nothing loads our DLL at all.
    if (-not (Test-Path -LiteralPath (Join-Path $game 'RE_Kenshi.dll'))) {
        Write-Warn "RE_Kenshi.dll is not in the game folder: the plugin will NOT load."
        Write-Warn "Install RE_Kenshi first (task P0-2)."
    }
    elseif (-not (Select-String -LiteralPath (Join-Path $game 'Plugins_x64.cfg') -Pattern '^\s*Plugin\s*=\s*RE_Kenshi\s*$' -Quiet)) {
        Write-Warn "RE_Kenshi.dll is present but Plugins_x64.cfg has no 'Plugin=RE_Kenshi' line."
        Write-Warn "Ogre will not load it, so the plugin will NOT load."
    }

    Write-Host ""
    Write-Host "DONE. Start Kenshi from Steam with your screen reader running."
    Write-Host "If nothing is spoken, read the log first:"
    Write-Host "  $target\$ModName.log"
}
catch {
    Write-Host ""
    Write-Err $_.Exception.Message
    exit 1
}
