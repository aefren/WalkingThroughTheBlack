# Walking Through the Black - installer.
#
# One double click, no decisions, no mouse inside the game, and reversible.
#
# The shape of this script is not decoration: EVERYTHING that could abort the
# install is checked while the game folder is still untouched, and only then is
# the first byte written. A player who is told "nothing was changed" has to be
# able to believe it.
#
#   -GameFolder   skip auto-detection (also what makes this testable)
#   -KeepREKenshi never install RE_Kenshi, even when it is missing

param(
    [string]$GameFolder,
    [switch]$KeepREKenshi
)

. "$PSScriptRoot\_lib.ps1"

$Root = Split-Path $PSScriptRoot -Parent

Write-Host "=== $Script:DisplayName - Kenshi accessibility - Installer ==="
Write-Host ""

try {
    # --- 1. Checks, with the game folder still intact ------------------------

    $payload = Get-Payload $Root
    $dll = ($payload | Where-Object { $_.To -eq "$Script:ModName.dll" }).From
    $version = Get-ModVersion $dll
    if ($version) { Write-Ok "This is $Script:DisplayName $version." }
    else { Write-Warn "Could not read the version from the DLL; installing anyway." }

    Write-Step "Looking for Kenshi in your Steam libraries..."
    $game = Resolve-GameFolder $GameFolder
    Write-Ok "Found the game at: $game"

    foreach ($sub in @('data', 'mods')) {
        $path = Join-Path $game $sub
        if (-not (Test-Path -LiteralPath $path)) {
            throw "The game folder has no '$sub' subfolder: $path"
        }
    }

    # RE_Kenshi only supports two builds of Kenshi. Installing onto another one
    # is a crash before the main menu, so it stops here rather than there.
    $gameVersion = Get-KenshiVersion $game
    if (-not $gameVersion) {
        Write-Warn "Could not read Kenshi's version from the executable; continuing."
    }
    elseif ($Script:SupportedGameVersions -notcontains $gameVersion) {
        throw @"
This copy of Kenshi is version $gameVersion, and RE_Kenshi supports only $($Script:SupportedGameVersions -join ' and ').
Installing onto $gameVersion would crash the game at startup, so nothing was changed.
"@
    }
    else { Write-Ok "Kenshi $gameVersion is supported." }

    $installer = Find-REKenshiInstaller $Root
    $haveREKenshi = Test-REKenshiInstalled $game
    if (-not $haveREKenshi -and -not $KeepREKenshi) {
        if (-not $installer) {
            throw @"
RE_Kenshi is not installed, and its installer is not in this download.
It is what loads this mod: without it nothing is spoken.
Re-extract the release keeping the 'rekenshi' folder next to install.bat, and run this again.
"@
        }
        Write-Step "Verifying the bundled RE_Kenshi installer..."
        if (-not (Test-REKenshiInstallerHash $installer)) {
            throw @"
The bundled RE_Kenshi installer is not the file this release was tested with.
  $installer
It will not be run. Re-download the release; if this keeps happening, do not run that file.
"@
        }
        Write-Ok "RE_Kenshi $Script:REKenshiVersion installer verified (SHA-256)."
    }

    # --- 2. RE_Kenshi ---------------------------------------------------------

    $rekenshiState = 'preexisting'
    if ($haveREKenshi) {
        $found = Get-REKenshiVersion $game
        if (-not $found) {
            Write-Ok "RE_Kenshi is already installed; leaving it alone."
        }
        elseif ($found -eq $Script:REKenshiVersion) {
            Write-Ok "RE_Kenshi $found is already installed; nothing to do."
        }
        else {
            # Their copy wins. Other plugins of theirs may depend on it, and
            # overwriting it would break every one of them to fix nothing.
            Write-Warn "RE_Kenshi $found is installed; this release was tested with $Script:REKenshiVersion."
            Write-Warn "Keeping yours. If the mod does not load, update RE_Kenshi and run this installer again."
        }
    }
    elseif ($KeepREKenshi) {
        # Recorded as absent rather than pre-existing: the uninstaller only ever
        # acts on 'installed-by-us', but a manifest that claims a component is
        # there when it is not is a lie somebody will read while debugging.
        $rekenshiState = 'absent'
        Write-Warn "RE_Kenshi is not installed and -KeepREKenshi was given: the mod will NOT load."
    }
    else {
        Write-Host ""
        Write-Step "Installing RE_Kenshi $Script:REKenshiVersion (this is what loads the mod)."
        Write-Step "It takes about 200 MB and a minute; Kenshi itself is not modified."

        # One string, not an array. NSIS requires /D= to be the last argument and
        # UNQUOTED, and PowerShell quotes any array element containing spaces --
        # which every "C:\Program Files (x86)\..." path does. Passed as one
        # string it reaches the installer exactly as written here.
        $arguments = "/S /D=$($game.TrimEnd('\'))"
        Write-Step "Command: `"$installer`" $arguments"
        $proc = Start-Process -FilePath $installer -ArgumentList $arguments -Wait -PassThru
        if ($proc.ExitCode -ne 0) {
            throw "RE_Kenshi's installer exited with code $($proc.ExitCode). Nothing of ours was written."
        }
        # This check is not paranoia, it is the observed behaviour: RE_Kenshi's
        # installer does its own detection, and when /D= points somewhere it does
        # not recognise as Kenshi it silently installs into the copy IT found
        # instead of the one we asked for. With a single normal install those are
        # the same folder and nothing is odd; with two copies of the game they are
        # not, and continuing would leave the mod beside a Kenshi that cannot
        # load it.
        if (-not (Test-REKenshiInstalled $game)) {
            throw @"
RE_Kenshi's installer finished, but RE_Kenshi.dll is not in
  $game
It installs where it detects Kenshi itself, so it may have gone to a different copy of
the game. Nothing of ours was written. Run RE_Kenshi's installer by hand from the
'rekenshi' folder, point it at the copy you play, and then run this installer again.
"@
        }
        $rekenshiState = 'installed-by-us'
        Write-Ok "RE_Kenshi installed."
    }

    # Recorded now, before the mod itself goes in. If anything below fails, the
    # uninstaller still knows that RE_Kenshi is ours to take away -- and a
    # half-installed state nobody can undo cleanly is worse than either end of it.
    Write-Manifest @{
        game                    = $game
        version                 = $version
        dir                     = "mods\$Script:ModName"
        rekenshi                = $rekenshiState
        plugins_cfg_line_added  = 0
        mods_cfg_line_added     = 0
        rekenshi_popup_disabled = 0
    }

    # --- 3. The mod ----------------------------------------------------------

    $target = Join-Path $game "mods\$Script:ModName"
    if (-not (Test-Path -LiteralPath $target)) {
        New-Item -ItemType Directory -Path $target -Force | Out-Null
    }

    $copied = 0
    foreach ($item in $payload) {
        $to = Join-Path $target $item.To
        if ($item.KeepExisting -and (Test-Path -LiteralPath $to)) {
            Write-Step "Kept your $($item.To); your settings were not overwritten."
            continue
        }
        $parent = Split-Path $to -Parent
        if (-not (Test-Path -LiteralPath $parent)) {
            New-Item -ItemType Directory -Path $parent -Force | Out-Null
        }
        Copy-Item -LiteralPath $item.From -Destination $to -Force
        $copied++
    }
    Write-Ok "Installed $copied files into mods\$Script:ModName\."

    # --- 4. The config outside our folder ------------------------------------

    $pluginsLineAdded = $false
    if (-not (Test-PluginsCfgHasREKenshi $game)) {
        if ($rekenshiState -eq 'installed-by-us') {
            $pluginsLineAdded = Add-REKenshiToPluginsCfg $game
        }
        else {
            Write-Warn "Plugins_x64.cfg has no 'Plugin=RE_Kenshi' line, so Ogre will not load it."
            Write-Warn "That file is yours and RE_Kenshi was not installed by us, so it was left alone."
            Write-Warn "Add the line 'Plugin=RE_Kenshi' above 'Plugin=RenderSystem_Direct3D11_x64' if the mod stays silent."
        }
    }

    # The most valuable accessibility decision in this whole script: Kenshi's
    # mod list is edited in a pre-game launcher, and the player never has to go
    # there. When this finishes, the mod is already on.
    $modsLineAdded = Enable-ModInModsCfg $game

    # The same decision one step further: RE_Kenshi puts its settings window
    # over the game on every launch and that window closes only with a mouse,
    # which for the player this mod is written for means it does not close.
    # Turned off through RE_Kenshi's own setting, and turned back on by the
    # uninstaller. Pointless when RE_Kenshi is not there at all.
    $popupDisabled = $false
    if ($rekenshiState -ne 'absent') {
        $popupDisabled = Set-REKenshiSettingsPopup -GameFolder $game -Enabled $false
    }

    Write-Manifest @{
        game                    = $game
        version                 = $version
        dir                     = "mods\$Script:ModName"
        rekenshi                = $rekenshiState
        plugins_cfg_line_added  = [int][bool]$pluginsLineAdded
        mods_cfg_line_added     = [int][bool]$modsLineAdded
        rekenshi_popup_disabled = [int][bool]$popupDisabled
    }
    Write-Ok "Recorded what was installed, so uninstalling removes exactly this and nothing else."

    Write-Host ""
    Write-Host "SUCCESS. Turn your screen reader on and start Kenshi from Steam, as always."
    Write-Host "You should hear: $Script:DisplayName, version $version."
    Write-Host ""
    Write-Host "Settings (language, timings) are in a plain text file you can edit:"
    Write-Host "  $target\$Script:ModName.cfg"
    Write-Host "If you hear nothing, the log is next to it:"
    Write-Host "  $target\$Script:ModName.log"
}
catch {
    Write-Host ""
    Write-Err $_.Exception.Message
    Write-Host ""
    Write-Host "Nothing further was installed. See README.md for how to do this by hand."
    exit 1
}
