# Walking Through the Black - uninstaller.
#
# Removes exactly what the manifest says was installed, and nothing else. The
# rule is old and was paid for: an uninstaller that guesses either leaves
# rubbish behind or takes away somebody else's framework.
#
# RE_Kenshi is never dismantled by hand. Its installer creates a downgraded
# Kenshi executable by binary patching, and picking that apart file by file is
# not something to improvise inside a player's game folder -- so removal goes
# through RE_Kenshi's own installer, which is the procedure its Readme gives.
#
#   -GameFolder      skip the manifest's record and act on this folder
#   -RemoveREKenshi  remove RE_Kenshi too, without asking (only if we installed it)
#   -KeepREKenshi    keep RE_Kenshi, without asking

param(
    [string]$GameFolder,
    [switch]$RemoveREKenshi,
    [switch]$KeepREKenshi
)

. "$PSScriptRoot\_lib.ps1"

$Root = Split-Path $PSScriptRoot -Parent

Write-Host "=== $Script:DisplayName - Kenshi accessibility - Uninstaller ==="
Write-Host ""

try {
    $manifest = Read-Manifest
    if ($GameFolder) {
        $game = Resolve-GameFolder $GameFolder
        Write-Ok "Using the folder given on the command line: $game"
    }
    elseif ($manifest -and (Test-GameFolder $manifest['game'])) {
        $game = $manifest['game']
        Write-Ok "Found the recorded installation at: $game"
    }
    else {
        Write-Step "No installation record found. Looking for the game..."
        $game = Resolve-GameFolder
        Write-Ok "Found the game at: $game"
        Write-Warn "Without a record, RE_Kenshi and Plugins_x64.cfg are left exactly as they are."
    }

    $target = Join-Path $game "mods\$Script:ModName"

    # 1. The settings file is the player's, and it is the one thing in that
    #    folder they cannot get back. Park a copy before the folder goes.
    $cfg = Join-Path $target "$Script:ModName.cfg"
    if (Test-Path -LiteralPath $cfg) {
        $dir = Split-Path $Script:ConfigBackupPath -Parent
        if (-not (Test-Path -LiteralPath $dir)) { New-Item -ItemType Directory -Path $dir -Force | Out-Null }
        Copy-Item -LiteralPath $cfg -Destination $Script:ConfigBackupPath -Force
        Write-Ok "Kept a copy of your settings at: $Script:ConfigBackupPath"
    }

    # 2. Our folder.
    if (Test-Path -LiteralPath $target) {
        Remove-Item -LiteralPath $target -Recurse -Force
        Write-Ok "Removed mods\$Script:ModName\."
    }
    else {
        Write-Ok "mods\$Script:ModName\ was not there."
    }

    # 3. Our line in the mod list, and only ours. The rest of that file, and its
    #    order, belong to the player.
    Disable-ModInModsCfg $game

    # 4. Plugins_x64.cfg: only if we were the ones who wrote that line.
    if ($manifest -and $manifest['plugins_cfg_line_added'] -eq '1') {
        Remove-REKenshiFromPluginsCfg $game
    }
    elseif (Test-PluginsCfgHasREKenshi $game) {
        Write-Step "Plugins_x64.cfg still enables RE_Kenshi; that line was not ours to remove."
    }

    # 5. RE_Kenshi's settings window, only if we were the ones who silenced it.
    if ($manifest -and $manifest['rekenshi_popup_disabled'] -eq '1') {
        Restore-REKenshiSettingsPopup $game
    }

    # 6. RE_Kenshi, only if we installed it, and never by deleting its files.
    if ($manifest -and $manifest['rekenshi'] -eq 'installed-by-us') {
        $remove = $false
        if ($RemoveREKenshi) { $remove = $true }
        elseif ($KeepREKenshi) { $remove = $false }
        else {
            Write-Host ""
            Write-Host "RE_Kenshi was installed by this mod's installer."
            Write-Host "Other Kenshi mods may use it, and leaving it does no harm."
            $answer = (Read-Host "Remove RE_Kenshi as well? Type yes to remove, anything else to keep").Trim()
            # ASCII only, on purpose: Windows PowerShell 5.1 reads a UTF-8 file
            # without a BOM as ANSI, so an accented character here would not
            # match what a Spanish keyboard actually typed.
            $remove = ($answer -match '^(y|yes|s|si)$')
        }

        if ($remove) {
            $installer = Find-REKenshiInstaller $Root
            if (-not $installer) {
                Write-Warn "RE_Kenshi's installer is not in this folder any more, so it was left installed."
                Write-Warn "To remove it: run RE_Kenshi's installer, pick your Kenshi folder and choose Uninstall."
            }
            else {
                Write-Host ""
                Write-Step "Opening RE_Kenshi's own uninstaller. It is readable with a screen reader."
                Write-Step "In it: check the Kenshi folder is $game, then choose Uninstall."
                Write-Step "This window waits until you close it."
                Start-Process -FilePath $installer -Wait | Out-Null
                if (Test-REKenshiInstalled $game) {
                    Write-Warn "RE_Kenshi is still installed. Nothing else of ours is left in the game."
                }
                else {
                    Write-Ok "RE_Kenshi was removed."
                }
            }
        }
        else {
            Write-Ok "RE_Kenshi was left installed."
        }
    }

    Remove-Manifest

    Write-Host ""
    Write-Host "DONE. Kenshi is back to how it was, and your saves are untouched."
    Write-Host "The .wttb.bak backups were left in place on purpose; they cost nothing."
    Write-Host "This folder can now be deleted."
}
catch {
    Write-Host ""
    Write-Err $_.Exception.Message
    exit 1
}
