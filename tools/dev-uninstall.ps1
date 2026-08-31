# Walking Through the Black - development uninstall.
#
# Removes exactly what dev-install.ps1 wrote, and nothing else: our mod folder
# and our one line in mods.cfg. RE_Kenshi, Plugins_x64.cfg, saves and every
# other mod are left untouched.

. "$PSScriptRoot\_kenshi.ps1"

$ModName = $Script:ModName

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
