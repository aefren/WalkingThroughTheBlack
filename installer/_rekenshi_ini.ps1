# Walking Through the Black - RE_Kenshi's own settings file.
#
# Shared by installer\_lib.ps1 and tools\_kenshi.ps1, dot-sourced after either
# of them, because it leans on their Write-Ok / Write-Warn / Backup-Once. One
# copy on purpose: this is the only routine in the project that edits a file
# belonging to another mod's author, and two copies of it would drift.
#
# Dot-source it:  . "$PSScriptRoot\_rekenshi_ini.ps1"

# RE_Kenshi opens its own settings window on top of the game at every launch,
# and that window is mouse-only: no key closes it and no key reaches anything
# inside it. For a sighted player it is one click; for the player this mod
# exists for it is a panel that never goes away. RE_Kenshi has a switch for it
# ("Open RE_Kenshi settings on startup", added in its 0.2.6), so this turns the
# window off through its own documented setting rather than around it.
#
# RE_Kenshi.ini is JSON despite the extension, and it is the player's file: only
# this one value is rewritten and every other byte stays where it was. When the
# file is not there yet -- the usual case right after RE_Kenshi is installed,
# because RE_Kenshi writes it on its first run -- a one-key file is created:
# RE_Kenshi fills in the rest from its defaults and saves them back, which the
# log shows it doing on every start ("Loading settings file / Saving settings").
#
# Returns $true when this call changed something.

$Script:REKenshiIniName    = 'RE_Kenshi.ini'
$Script:REKenshiIniMinimal = "{`r`n    `"OpenSettingOnStart`": false`r`n}`r`n"

function Set-REKenshiSettingsPopup {
    param([string]$GameFolder, [bool]$Enabled)

    $ini  = Join-Path $GameFolder $Script:REKenshiIniName
    $want = if ($Enabled) { 'true' } else { 'false' }

    if (-not (Test-Path -LiteralPath $ini)) {
        if ($Enabled) { return $false }   # absent means RE_Kenshi's default, which is on
        [IO.File]::WriteAllText($ini, $Script:REKenshiIniMinimal)
        Write-Ok "RE_Kenshi's settings window will not open on startup."
        return $true
    }

    $text  = [IO.File]::ReadAllText($ini)
    $regex = [regex]'("OpenSettingOnStart"\s*:\s*)(true|false)'
    $match = $regex.Match($text)

    if (-not $match.Success) {
        Write-Warn "$Script:REKenshiIniName has no OpenSettingOnStart line; left as it is."
        return $false
    }
    if ($match.Groups[2].Value -eq $want) { return $false }

    Backup-Once $ini
    [IO.File]::WriteAllText($ini, $regex.Replace($text, ('${1}' + $want), 1))
    if ($Enabled) { Write-Ok "RE_Kenshi's settings window opens on startup again." }
    else          { Write-Ok "RE_Kenshi's settings window will not open on startup." }
    return $true
}

# Undo, for the uninstaller: back to RE_Kenshi's own default. The file we may
# have created only goes if RE_Kenshi never got to it -- once it has written
# real settings into it, that file is the player's.
function Restore-REKenshiSettingsPopup {
    param([string]$GameFolder)

    $ini = Join-Path $GameFolder $Script:REKenshiIniName
    if (-not (Test-Path -LiteralPath $ini)) { return }

    if ([IO.File]::ReadAllText($ini) -eq $Script:REKenshiIniMinimal) {
        Remove-Item -LiteralPath $ini -Force
        Write-Ok "Removed the $Script:REKenshiIniName we wrote; RE_Kenshi never used it."
        return
    }
    Set-REKenshiSettingsPopup -GameFolder $GameFolder -Enabled $true | Out-Null
}
