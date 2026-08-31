# Walking Through the Black - development uninstall.
#
# Removes exactly what dev-install.ps1 wrote, and nothing else: our mod folder
# and our one line in mods.cfg. RE_Kenshi, Plugins_x64.cfg, saves and every
# other mod are left untouched.

$ErrorActionPreference = 'Stop'

$ModName = 'WalkingThroughTheBlack'

function Write-Ok  { param([string]$m) Write-Host "[OK] $m" }
function Write-Err { param([string]$m) Write-Host "[ERROR] $m" }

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
    Write-Host "=== Walking Through the Black - dev uninstall ==="
    Write-Host ""

    $game = Find-GameFolder
    if (-not $game) { throw "Kenshi not found in any Steam library. Nothing was changed." }
    Write-Ok "Found the game at: $game"

    $target = Join-Path $game "mods\$ModName"
    if (Test-Path -LiteralPath $target) {
        Remove-Item -LiteralPath $target -Recurse -Force
        Write-Ok "Removed mods\$ModName\."
    }
    else {
        Write-Ok "mods\$ModName\ was not there."
    }

    # Only our line. The rest of the list, and its order, belong to the player.
    $cfg = Join-Path $game 'data\mods.cfg'
    if (Test-Path -LiteralPath $cfg) {
        $lines = @(Get-Content -LiteralPath $cfg)
        $kept  = @($lines | Where-Object { $_.Trim() -ne "$ModName.mod" -and $_.Trim() -ne '' })
        if ($kept.Count -ne @($lines | Where-Object { $_.Trim() -ne '' }).Count) {
            Set-Content -LiteralPath $cfg -Value $kept -Encoding ASCII
            Write-Ok "Removed $ModName.mod from mods.cfg."
        }
        else {
            Write-Ok "mods.cfg did not list us."
        }
    }

    Write-Host ""
    Write-Host "DONE. Kenshi is back to how it was; your saves are untouched."
    Write-Host "The mods.cfg.wttb.bak backup was left in place on purpose."
}
catch {
    Write-Host ""
    Write-Err $_.Exception.Message
    exit 1
}
