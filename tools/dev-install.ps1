# Walking Through the Black - development install.
#
# Copies the built plugin into the Steam copy of Kenshi and enables it.
# This script and dev-uninstall.ps1 are the ONLY sanctioned way of touching the
# game folder (see CLAUDE.md). Windows PowerShell 5.1; no pwsh required.
#
# Everything it writes lives in mods\WalkingThroughTheBlack\, except one line
# appended to data\mods.cfg and one value in RE_Kenshi.ini -- both backed up
# first, both left alone when they already say what we want. The Plugins_x64.cfg
# line belongs to RE_Kenshi's own installer; not touched here.

param([string]$MarkerCampaignRecovery)

. "$PSScriptRoot\_kenshi.ps1"

$ModName = $Script:ModName
$Repo    = Split-Path $PSScriptRoot -Parent

try {
    Write-Host "=== Walking Through the Black - dev install ==="
    Write-Host ""

    # Nothing is written until every input has been checked.
    $dll = Join-Path $Repo 'build\x64\Release\WalkingThroughTheBlack.dll'
    if (-not (Test-Path -LiteralPath $dll)) {
        throw "Plugin not built. Expected: $dll`nBuild it first (Release|x64)."
    }

    # KeepExisting marks the files a player edits. Overwriting somebody's settings
    # on every reinstall is how a mod loses the trust of the person using it, and
    # here the same rule stops a dev iteration from wiping the cfg being tested.
    $payload = @(
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\alert1.wav'); To = 'sounds\sonar\alert1.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\alert2.wav'); To = 'sounds\sonar\alert2.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\alert3.wav'); To = 'sounds\sonar\alert3.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\combat1.wav'); To = 'sounds\sonar\combat1.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\dead1.wav'); To = 'sounds\sonar\dead1.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\unit1.wav'); To = 'sounds\sonar\unit1.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\animal1.wav'); To = 'sounds\sonar\animal1.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\ping1.wav'); To = 'sounds\sonar\ping1.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\ally1.wav'); To = 'sounds\sonar\ally1.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\item1.wav'); To = 'sounds\sonar\item1.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\building1.wav'); To = 'sounds\sonar\building1.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\building2.wav'); To = 'sounds\sonar\building2.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\focus1.wav'); To = 'sounds\sonar\focus1.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\focus2.wav'); To = 'sounds\sonar\focus2.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\focus3.wav'); To = 'sounds\sonar\focus3.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\focus4.wav'); To = 'sounds\sonar\focus4.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\focus5.wav'); To = 'sounds\sonar\focus5.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\focus6.wav'); To = 'sounds\sonar\focus6.wav' },
        @{ From = (Join-Path $Repo 'mod\sounds\sonar\focus7.wav'); To = 'sounds\sonar\focus7.wav' },
        @{ From = $dll;                                              To = "$ModName.dll" },
        @{ From = (Join-Path $Repo "mod\$ModName.mod");              To = "$ModName.mod" },
        @{ From = (Join-Path $Repo 'mod\RE_Kenshi.json');            To = 'RE_Kenshi.json' },
        @{ From = (Join-Path $Repo "mod\$ModName.cfg");              To = "$ModName.cfg"; KeepExisting = $true },
        @{ From = (Join-Path $Repo 'mod\lang\es.lang');              To = 'lang\es.lang' },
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
    if ($MarkerCampaignRecovery) {
        if (Get-Process -Name 'kenshi*' -ErrorAction SilentlyContinue) {
            throw 'Close Kenshi before recovering marker lists.'
        }
        . "$PSScriptRoot\_marker-campaign.ps1"
        Restore-MarkerCampaign -ModFolder $target -PlanPath $MarkerCampaignRecovery
    }
    if (-not (Test-Path -LiteralPath $target)) {
        New-Item -ItemType Directory -Path $target -Force | Out-Null
    }
    $copied = 0
    foreach ($item in $payload) {
        $to = Join-Path $target $item.To
        if ($item.KeepExisting -and (Test-Path -LiteralPath $to)) {
            Write-Step "Kept the $($item.To) already there; the shipped one was not copied over it."
            continue
        }
        $parent = Split-Path $to -Parent
        if (-not (Test-Path -LiteralPath $parent)) {
            New-Item -ItemType Directory -Path $parent -Force | Out-Null
        }
        Copy-Item -LiteralPath $item.From -Destination $to -Force
        $copied++
    }
    Write-Ok "Installed $copied files into mods\$ModName\."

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

    # 3. RE_Kenshi's settings window opens over the game at every launch and
    #    closes only with a mouse, so here it does not close. Off via its own
    #    setting; dev-uninstall.ps1 puts it back.
    Set-REKenshiSettingsPopup -GameFolder $game -Enabled $false | Out-Null

    # 4. RE_Kenshi has to be there or nothing loads our DLL at all.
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
