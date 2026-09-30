# Walking Through the Black - shared helpers for the installer and uninstaller.
# Windows PowerShell 5.1 (ships with Windows); no pwsh required, because a blind
# player should not have to install anything before installing this.
#
# These two scripts, and tools\dev-install.ps1 in the repo, are the ONLY
# sanctioned way of touching a Kenshi folder (see CLAUDE.md). Everything they
# write lives in mods\WalkingThroughTheBlack\, except three documented config
# edits -- each backed up first, each idempotent, each recorded in the manifest
# so the uninstaller undoes exactly what was done and nothing else.

$ErrorActionPreference = 'Stop'

$Script:ModName      = 'WalkingThroughTheBlack'
$Script:DisplayName  = 'Walking Through the Black'
$Script:SteamAppId   = '233860'
$Script:GameDirName  = 'Kenshi'
$Script:GameExeRel   = 'kenshi_x64.exe'

# The versions of Kenshi RE_Kenshi supports. Installing onto any other one is a
# crash at startup, so it is checked before anything is written.
$Script:SupportedGameVersions = @('1.0.65', '1.0.68')

# The RE_Kenshi we ship and pin. The hash is checked before the installer is
# run: it is an unsigned third-party executable and we run it elevated, so
# "it is the file we tested" has to be something we verify, not assume.
$Script:REKenshiVersion = '0.3.5'
$Script:REKenshiExeName = 'RE_Kenshi_v0.3.5.exe'
$Script:REKenshiSha256  = 'F646C53B8846FF20B0CE020691BE0662DF20609FC3062897E351FC01F064E43A'

# Outside the game folder AND outside the download, which the player may move or
# delete. Without this the uninstaller would have to guess, and guessing means
# either leaving rubbish behind or deleting somebody else's RE_Kenshi.
$Script:ManifestPath = Join-Path $env:LOCALAPPDATA 'WalkingThroughTheBlack\install-manifest.txt'

# Where a config worth keeping is parked when the mod folder is deleted.
$Script:ConfigBackupPath = Join-Path $env:LOCALAPPDATA "WalkingThroughTheBlack\$Script:ModName.cfg.bak"

# --- Output ------------------------------------------------------------------
# This runs in a console the player is reading with a screen reader: one idea per
# line, a prefix that says what kind of line it is, no progress bars, no ASCII
# art, no spinners. Everything here is read out loud by something.

function Write-Step { param([string]$Msg) Write-Host "  $Msg" }
function Write-Ok   { param([string]$Msg) Write-Host "[OK] $Msg" }
function Write-Warn { param([string]$Msg) Write-Host "[WARNING] $Msg" }
function Write-Err  { param([string]$Msg) Write-Host "[ERROR] $Msg" }

# --- Finding the game --------------------------------------------------------

function Test-GameFolder {
    param([string]$Path)
    if (-not $Path) { return $false }
    return (Test-Path -LiteralPath (Join-Path $Path $Script:GameExeRel))
}

# Walk Steam's own library list, so a copy on a second disk is found too.
function Find-GameFolder {
    $libraries = @()

    $steamPath = $null
    try { $steamPath = (Get-ItemProperty 'HKCU:\Software\Valve\Steam' -Name SteamPath -ErrorAction Stop).SteamPath } catch {}
    if (-not $steamPath) {
        try { $steamPath = (Get-ItemProperty 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam' -Name InstallPath -ErrorAction Stop).InstallPath } catch {}
    }
    if ($steamPath) {
        $libraries += $steamPath
        $vdf = Join-Path $steamPath 'steamapps\libraryfolders.vdf'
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
        $game = Join-Path $lib ('steamapps\common\' + $Script:GameDirName)
        if (Test-GameFolder $game) { return $game }
    }
    return $null
}

# Auto-detect; if that fails, ask. Three tries, then nothing is touched.
function Resolve-GameFolder {
    param([string]$Given)

    if ($Given) {
        if (Test-GameFolder $Given) { return $Given }
        throw "That folder does not contain $Script:GameExeRel : $Given"
    }

    $game = Find-GameFolder
    if ($game) { return $game }

    Write-Host ""
    Write-Host "Could not find Kenshi in any Steam library."
    Write-Host "Type the full path to the game folder (the one that contains $Script:GameExeRel)"
    Write-Host "and press Enter. Example: C:\Games\Steam\steamapps\common\Kenshi"
    for ($i = 0; $i -lt 3; $i++) {
        $manual = (Read-Host "Game folder").Trim().Trim('"')
        if (Test-GameFolder $manual) { return $manual }
        if ($manual) { Write-Host "That folder does not contain $Script:GameExeRel. Try again." }
    }
    throw "No valid game folder given. Nothing was changed."
}

# Kenshi's executable carries its version as a plain string and nothing else
# does -- there is no registry key and Steam's manifest only has a build id.
# Returns e.g. "1.0.68", or $null when the exe holds no single clear answer.
function Get-KenshiVersion {
    param([string]$GameFolder)
    try {
        $exe = Join-Path $GameFolder $Script:GameExeRel
        $text = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($exe))
        $found = @([regex]::Matches($text, '1\.0\.[0-9]{2}') | ForEach-Object { $_.Value } | Select-Object -Unique)
        if ($found.Count -eq 1) { return $found[0] }
        return $null
    }
    catch { return $null }
}

# --- RE_Kenshi ---------------------------------------------------------------

function Test-REKenshiInstalled {
    param([string]$GameFolder)
    return (Test-Path -LiteralPath (Join-Path $GameFolder 'RE_Kenshi.dll'))
}

# RE_Kenshi.dll has no version resource, but it does carry its own version as
# the one "0.x.y" string its update checker compares against. Best effort: when
# the answer is not unambiguous we say so rather than guess, because the only
# thing we do with it is decide whether to leave the player's copy alone.
function Get-REKenshiVersion {
    param([string]$GameFolder)
    try {
        $dll = Join-Path $GameFolder 'RE_Kenshi.dll'
        if (-not (Test-Path -LiteralPath $dll)) { return $null }
        $text = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($dll))
        # "0.0.0" is in there too: it is the placeholder its update checker uses
        # for "no known latest version", not a version anybody ever shipped.
        $found = @([regex]::Matches($text, '0\.[0-9]+\.[0-9]+') |
                   ForEach-Object { $_.Value } |
                   Where-Object { $_ -ne '0.0.0' } |
                   Select-Object -Unique)
        if ($found.Count -eq 1) { return $found[0] }
        return $null
    }
    catch { return $null }
}

# The bundled installer, wherever this script is running from: a release
# download has rekenshi\ next to install.bat, the repo has plugin\RE_Kenshi_*\.
function Find-REKenshiInstaller {
    param([string]$Root)
    foreach ($rel in @("rekenshi\$Script:REKenshiExeName",
                       "plugin\RE_Kenshi_v$Script:REKenshiVersion\$Script:REKenshiExeName")) {
        $candidate = Join-Path $Root $rel
        if (Test-Path -LiteralPath $candidate) { return $candidate }
    }
    return $null
}

function Test-REKenshiInstallerHash {
    param([string]$Path)
    $actual = (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash
    return ($actual -eq $Script:REKenshiSha256)
}

# --- Config files ------------------------------------------------------------
# Every edit below preserves every other line, its order and its bytes. These
# are the player's files: mods.cfg is their mod list and its order is
# meaningful, Plugins_x64.cfg may carry things no mod of ours knows about, and
# RE_Kenshi.ini holds settings somebody may have spent an evening tuning.

function Backup-Once {
    param([string]$Path)
    $backup = "$Path.wttb.bak"
    if ((Test-Path -LiteralPath $Path) -and -not (Test-Path -LiteralPath $backup)) {
        Copy-Item -LiteralPath $Path -Destination $backup -Force
        Write-Ok ("Backed up " + (Split-Path $Path -Leaf) + " to " + (Split-Path $backup -Leaf) + ".")
    }
}

# Returns $true when the line was added, $false when it was already there.
function Enable-ModInModsCfg {
    param([string]$GameFolder)

    $cfg  = Join-Path $GameFolder 'data\mods.cfg'
    $line = "$Script:ModName.mod"

    Backup-Once $cfg

    $lines = @()
    if (Test-Path -LiteralPath $cfg) {
        $lines = @(Get-Content -LiteralPath $cfg | Where-Object { $_.Trim() -ne '' })
    }
    if ($lines -contains $line) {
        Write-Ok "Already enabled in mods.cfg; left as it is."
        return $false
    }

    # The end of the list: load order matters in Kenshi, and ours is code-only,
    # so the least intrusive place is last.
    Set-Content -LiteralPath $cfg -Value ($lines + $line) -Encoding ASCII
    Write-Ok "Enabled $line in mods.cfg."
    return $true
}

function Disable-ModInModsCfg {
    param([string]$GameFolder)

    $cfg  = Join-Path $GameFolder 'data\mods.cfg'
    $line = "$Script:ModName.mod"
    if (-not (Test-Path -LiteralPath $cfg)) { return }

    $lines = @(Get-Content -LiteralPath $cfg)
    $kept  = @($lines | Where-Object { $_.Trim() -ne $line -and $_.Trim() -ne '' })
    if ($kept.Count -ne @($lines | Where-Object { $_.Trim() -ne '' }).Count) {
        Set-Content -LiteralPath $cfg -Value $kept -Encoding ASCII
        Write-Ok "Removed $line from mods.cfg."
    }
    else {
        Write-Ok "mods.cfg did not list us."
    }
}

function Test-PluginsCfgHasREKenshi {
    param([string]$GameFolder)
    $cfg = Join-Path $GameFolder 'Plugins_x64.cfg'
    if (-not (Test-Path -LiteralPath $cfg)) { return $false }
    return [bool](Select-String -LiteralPath $cfg -Pattern '^\s*Plugin\s*=\s*RE_Kenshi\s*$' -Quiet)
}

# RE_Kenshi's own installer writes this line, and normally we never touch it.
# This is the repair path for the case where it did not: without the line Ogre
# never loads RE_Kenshi, and without RE_Kenshi nothing loads us -- a silence
# with no explanation, which is the failure mode this project exists to avoid.
# Returns $true when the line was added.
function Add-REKenshiToPluginsCfg {
    param([string]$GameFolder)

    $cfg = Join-Path $GameFolder 'Plugins_x64.cfg'
    if (-not (Test-Path -LiteralPath $cfg)) {
        Write-Warn "Plugins_x64.cfg is missing; cannot enable RE_Kenshi."
        return $false
    }
    if (Test-PluginsCfgHasREKenshi $GameFolder) { return $false }

    Backup-Once $cfg

    # Immediately before the render system, as RE_Kenshi's README requires.
    $lines = @(Get-Content -LiteralPath $cfg)
    $out = @()
    $inserted = $false
    foreach ($line in $lines) {
        if (-not $inserted -and $line -match '^\s*Plugin\s*=\s*RenderSystem_') {
            $out += 'Plugin=RE_Kenshi'
            $inserted = $true
        }
        $out += $line
    }
    if (-not $inserted) { $out += 'Plugin=RE_Kenshi' }

    Set-Content -LiteralPath $cfg -Value $out -Encoding ASCII
    Write-Ok "Added Plugin=RE_Kenshi to Plugins_x64.cfg."
    return $true
}

function Remove-REKenshiFromPluginsCfg {
    param([string]$GameFolder)

    $cfg = Join-Path $GameFolder 'Plugins_x64.cfg'
    if (-not (Test-Path -LiteralPath $cfg)) { return }

    $lines = @(Get-Content -LiteralPath $cfg)
    $kept  = @($lines | Where-Object { $_ -notmatch '^\s*Plugin\s*=\s*RE_Kenshi\s*$' })
    if ($kept.Count -ne $lines.Count) {
        Set-Content -LiteralPath $cfg -Value $kept -Encoding ASCII
        Write-Ok "Removed Plugin=RE_Kenshi from Plugins_x64.cfg."
    }
}

# --- Manifest ----------------------------------------------------------------

function Write-Manifest {
    param([hashtable]$Values)
    $dir = Split-Path $Script:ManifestPath -Parent
    if (-not (Test-Path -LiteralPath $dir)) { New-Item -ItemType Directory -Path $dir -Force | Out-Null }
    $lines = @()
    foreach ($key in @('game', 'version', 'dir', 'rekenshi',
                       'plugins_cfg_line_added', 'mods_cfg_line_added',
                       'rekenshi_popup_disabled')) {
        $lines += ("{0}={1}" -f $key, $Values[$key])
    }
    Set-Content -LiteralPath $Script:ManifestPath -Value $lines -Encoding UTF8
}

# Returns a hashtable of what the installer recorded, or $null when there is no
# record: a reinstalled Windows, a manual install, or a first-ever uninstall.
function Read-Manifest {
    if (-not (Test-Path -LiteralPath $Script:ManifestPath)) { return $null }
    $values = @{}
    foreach ($line in (Get-Content -LiteralPath $Script:ManifestPath)) {
        $eq = $line.IndexOf('=')
        if ($eq -gt 0) { $values[$line.Substring(0, $eq)] = $line.Substring($eq + 1) }
    }
    if (-not $values['game']) { return $null }
    return $values
}

function Remove-Manifest {
    if (Test-Path -LiteralPath $Script:ManifestPath) {
        Remove-Item -LiteralPath $Script:ManifestPath -Force
    }
}

# --- The mod's own version ---------------------------------------------------

# Read off the DLL that is about to be installed, which is stamped from
# Version.h at build time. No second place to keep it in step.
function Get-ModVersion {
    param([string]$DllPath)
    $v = (Get-Item -LiteralPath $DllPath).VersionInfo.FileVersion
    if (-not $v) { return $null }
    return $v.Trim()
}

# The files that make up the mod, resolved from wherever this is running: a
# release download has mod\ next to install.bat; the repo has mod\ plus a built
# DLL under build\ and the voice DLLs under plugin\.
function Get-Payload {
    param([string]$Root)

    $mod = Join-Path $Root 'mod'
    if (-not (Test-Path -LiteralPath $mod)) { throw "This download is incomplete: no 'mod' folder next to install.bat." }

    $dll = Join-Path $mod "$Script:ModName.dll"
    if (-not (Test-Path -LiteralPath $dll)) {
        $dll = Join-Path $Root "build\x64\Release\$Script:ModName.dll"
    }
    $tolk = Join-Path $mod 'Tolk.dll'
    if (-not (Test-Path -LiteralPath $tolk)) { $tolk = Join-Path $Root 'plugin\Tolk.dll' }
    $nvda = Join-Path $mod 'nvdaControllerClient64.dll'
    if (-not (Test-Path -LiteralPath $nvda)) { $nvda = Join-Path $Root 'plugin\nvdaControllerClient64.dll' }

    # KeepExisting marks the files that become the player's the moment they are
    # installed. A reinstall must never overwrite settings somebody tuned by ear.
    $payload = @(
        @{ From = (Join-Path $Root 'mod\sounds\sonar\focus1.wav'); To = 'sounds\sonar\focus1.wav' },
        @{ From = (Join-Path $Root 'mod\sounds\sonar\focus2.wav'); To = 'sounds\sonar\focus2.wav' },
        @{ From = (Join-Path $Root 'mod\sounds\sonar\focus3.wav'); To = 'sounds\sonar\focus3.wav' },
        @{ From = (Join-Path $Root 'mod\sounds\sonar\focus4.wav'); To = 'sounds\sonar\focus4.wav' },
        @{ From = (Join-Path $Root 'mod\sounds\sonar\focus5.wav'); To = 'sounds\sonar\focus5.wav' },
        @{ From = (Join-Path $Root 'mod\sounds\sonar\focus6.wav'); To = 'sounds\sonar\focus6.wav' },
        @{ From = (Join-Path $Root 'mod\sounds\sonar\focus7.wav'); To = 'sounds\sonar\focus7.wav' },
        @{ From = (Join-Path $Root 'mod\sounds\sonar\alert1.wav'); To = 'sounds\sonar\alert1.wav' },
        @{ From = (Join-Path $Root 'mod\sounds\sonar\alert2.wav'); To = 'sounds\sonar\alert2.wav' },
        @{ From = (Join-Path $Root 'mod\sounds\sonar\alert3.wav'); To = 'sounds\sonar\alert3.wav' },
        @{ From = (Join-Path $Root 'mod\sounds\sonar\combat1.wav'); To = 'sounds\sonar\combat1.wav' },
        @{ From = (Join-Path $Root 'mod\sounds\sonar\dead1.wav'); To = 'sounds\sonar\dead1.wav' },
        @{ From = (Join-Path $Root 'mod\sounds\sonar\unit1.wav'); To = 'sounds\sonar\unit1.wav' },
        @{ From = (Join-Path $Root 'mod\sounds\sonar\animal1.wav'); To = 'sounds\sonar\animal1.wav' },
        @{ From = (Join-Path $Root 'mod\sounds\sonar\ping1.wav'); To = 'sounds\sonar\ping1.wav' },
        @{ From = (Join-Path $Root 'mod\sounds\sonar\ally1.wav'); To = 'sounds\sonar\ally1.wav' },
        @{ From = (Join-Path $Root 'mod\sounds\sonar\item1.wav'); To = 'sounds\sonar\item1.wav' },
        @{ From = $dll;                                    To = "$Script:ModName.dll" },
        @{ From = (Join-Path $mod "$Script:ModName.mod");   To = "$Script:ModName.mod" },
        @{ From = (Join-Path $mod 'RE_Kenshi.json');        To = 'RE_Kenshi.json' },
        @{ From = (Join-Path $mod "$Script:ModName.cfg");   To = "$Script:ModName.cfg"; KeepExisting = $true },
        @{ From = (Join-Path $mod 'lang\es.lang');          To = 'lang\es.lang' },
        @{ From = $tolk;                                    To = 'Tolk.dll' },
        @{ From = $nvda;                                    To = 'nvdaControllerClient64.dll' }
    )

    foreach ($item in $payload) {
        if (-not (Test-Path -LiteralPath $item.From)) {
            throw "This download is incomplete: missing $($item.To). Expected it at $($item.From)"
        }
    }
    return $payload
}

# --- RE_Kenshi's own settings file -------------------------------------------

. "$PSScriptRoot\_rekenshi_ini.ps1"
