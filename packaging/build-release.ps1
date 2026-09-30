# Walking Through the Black - build the distributable release from the repo.
#
# The layout it produces is exactly what installer\install.ps1 expects:
#
#   WalkingThroughTheBlack-<version>\
#     install.bat, uninstall.bat, README.md, LICENSE
#     installer\   _lib.ps1, _rekenshi_ini.ps1, install.ps1, uninstall.ps1
#     mod\         the DLL, the .mod, the .cfg, RE_Kenshi.json, the two voice
#                  DLLs and lang\
#     rekenshi\    the pinned RE_Kenshi installer, its readme and its licences
#
# Nothing here touches a game folder: that is the installer's job alone.

$ErrorActionPreference = 'Stop'

$Root = Split-Path $PSScriptRoot -Parent
$ModName = 'WalkingThroughTheBlack'

# The installer's own library, for the things a release must agree with it on:
# the pinned RE_Kenshi version, its expected hash, and the [OK]/[WARNING] output
# style. Dot-sourced first, so the heading helper defined below wins over its
# plainer one rather than the other way round.
. (Join-Path $Root 'installer\_lib.ps1')

function Write-Step { param([string]$Msg) Write-Host ""; Write-Host "== $Msg ==" }

# Windows' own bsdtar, by absolute path on purpose: a plain "tar" picks up Git
# Bash's GNU tar when this runs from such a shell, and GNU tar reads "D:\..." as
# a remote host ("Cannot connect to D") instead of a path.
$Tar = Join-Path $env:SystemRoot 'System32\tar.exe'
if (-not (Test-Path -LiteralPath $Tar)) { throw "Windows' tar.exe was not found at $Tar" }

# --- The version, read off the binary that will ship ---------------------------
# Version.h is the source of truth, the resource compiler stamps it into the DLL,
# and everything downstream reads it from there. The only way those can disagree
# is a stale build, which is exactly what the cross-check below catches.

Write-Step "Reading the version"
$dll = Join-Path $Root "build\x64\Release\$ModName.dll"
if (-not (Test-Path -LiteralPath $dll)) {
    throw "The plugin is not built. Expected: $dll`nBuild it first (Release|x64)."
}
$Version = (Get-Item -LiteralPath $dll).VersionInfo.FileVersion
if (-not $Version) { throw "The built DLL carries no version resource: $dll" }
$Version = $Version.Trim()

$header = Get-Content -LiteralPath (Join-Path $Root 'src\WalkingThroughTheBlack\Version.h') -Raw
$parts = @('MAJOR', 'MINOR', 'PATCH') | ForEach-Object {
    [regex]::Match($header, "WTTB_VERSION_$_\s+([0-9]+)").Groups[1].Value
}
$headerVersion = $parts -join '.'
if ($headerVersion -ne $Version) {
    throw @"
The built DLL is stale: it says $Version, Version.h says $headerVersion.
Rebuild (Release|x64) before packaging, or the release would ship a binary that
announces a version nobody can match to a source tree.
"@
}
Write-Ok "Version $Version (DLL and Version.h agree)."

# A DLL older than the code it was built from is the same failure with a
# friendlier face: it builds, it runs, and it is not what is in the repo.
$newest = Get-ChildItem -LiteralPath (Join-Path $Root 'src\WalkingThroughTheBlack') -File |
          Where-Object { $_.Extension -in @('.cpp', '.h', '.rc') } |
          Sort-Object LastWriteTime -Descending | Select-Object -First 1
if ($newest -and $newest.LastWriteTime -gt (Get-Item -LiteralPath $dll).LastWriteTime) {
    Write-Warn "$($newest.Name) is newer than the built DLL. Rebuild unless you know why."
}

Write-Host "=== $ModName - building release $Version ==="

# --- The pinned RE_Kenshi -------------------------------------------------------
# The player gets it in the same download, because sending a blind player to
# GitHub to pick between two zips is the friction this mod exists to remove. It
# is GPLv3 like us, so redistributing it is fine as long as its licences travel
# with it -- which is why the whole folder is copied, not just the exe.

Write-Step "Checking the bundled RE_Kenshi"
$rekenshiDir = Join-Path $Root "plugin\RE_Kenshi_v$Script:REKenshiVersion"
$rekenshiExe = Join-Path $rekenshiDir $Script:REKenshiExeName
if (-not (Test-Path -LiteralPath $rekenshiExe)) {
    throw @"
The pinned RE_Kenshi is missing: $rekenshiExe
Extract plugin\RE_Kenshi_v$Script:REKenshiVersion.zip there before building a release.
"@
}
if (-not (Test-REKenshiInstallerHash $rekenshiExe)) {
    throw "The pinned RE_Kenshi installer does not match the SHA-256 recorded in installer\_lib.ps1."
}
Write-Ok "RE_Kenshi $Script:REKenshiVersion verified (SHA-256)."

# --- Assemble -------------------------------------------------------------------

$Releases = Join-Path $Root 'releases'
$Out = Join-Path $Releases "$ModName-$Version"
if (Test-Path -LiteralPath $Out) { Remove-Item -LiteralPath $Out -Recurse -Force }
New-Item -ItemType Directory -Path $Out -Force | Out-Null

Write-Step "Collecting the mod"
$modOut = Join-Path $Out 'mod'
New-Item -ItemType Directory -Path (Join-Path $modOut 'lang') -Force | Out-Null

$files = @(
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
        @{ From = (Join-Path $Root 'mod\sounds\sonar\building1.wav'); To = 'sounds\sonar\building1.wav' },
        @{ From = (Join-Path $Root 'mod\sounds\sonar\building2.wav'); To = 'sounds\sonar\building2.wav' },
    @{ From = $dll;                                                       To = "$ModName.dll" },
    @{ From = (Join-Path $Root "mod\$ModName.mod");                       To = "$ModName.mod" },
    @{ From = (Join-Path $Root "mod\$ModName.cfg");                       To = "$ModName.cfg" },
    @{ From = (Join-Path $Root 'mod\RE_Kenshi.json');                     To = 'RE_Kenshi.json' },
    @{ From = (Join-Path $Root 'mod\lang\es.lang');                       To = 'lang\es.lang' },
    @{ From = (Join-Path $Root 'plugin\Tolk.dll');                        To = 'Tolk.dll' },
    @{ From = (Join-Path $Root 'plugin\nvdaControllerClient64.dll');      To = 'nvdaControllerClient64.dll' }
)
foreach ($file in $files) {
    if (-not (Test-Path -LiteralPath $file.From)) { throw "Missing from the repo: $($file.From)" }
    $parent = Split-Path (Join-Path $modOut $file.To) -Parent
    New-Item -ItemType Directory -Path $parent -Force | Out-Null
    Copy-Item -LiteralPath $file.From -Destination (Join-Path $modOut $file.To) -Force
    Write-Ok ("mod\" + $file.To)
}

Write-Step "Copying RE_Kenshi"
$rekOut = Join-Path $Out 'rekenshi'
New-Item -ItemType Directory -Path $rekOut -Force | Out-Null
Copy-Item -Path (Join-Path $rekenshiDir '*') -Destination $rekOut -Recurse -Force
Write-Ok ("rekenshi\ (" + [math]::Round((Get-Item -LiteralPath $rekenshiExe).Length / 1MB, 1) + " MB installer, plus its readme and licences)")

Write-Step "Copying the installer and the documentation"
foreach ($file in @('install.bat', 'uninstall.bat', 'README.md', 'LICENSE')) {
    $from = Join-Path $Root $file
    if (-not (Test-Path -LiteralPath $from)) { throw "Missing from the repo: $from" }
    Copy-Item -LiteralPath $from -Destination $Out -Force
    Write-Ok $file
}
$installerOut = Join-Path $Out 'installer'
New-Item -ItemType Directory -Path $installerOut -Force | Out-Null
Copy-Item -Path (Join-Path $Root 'installer\*.ps1') -Destination $installerOut -Force
Write-Ok "installer\"

# --- The zip the player downloads ------------------------------------------------

Write-Step "Zipping the release"
$releaseZip = Join-Path $Releases "$ModName-$Version.zip"
if (Test-Path -LiteralPath $releaseZip) { Remove-Item -LiteralPath $releaseZip -Force }
Push-Location $Releases
try {
    & $Tar -a -cf $releaseZip (Split-Path $Out -Leaf)
    if ($LASTEXITCODE -ne 0) { throw "tar failed zipping the release." }
}
finally { Pop-Location }

$sizeMb = [math]::Round((Get-Item -LiteralPath $releaseZip).Length / 1MB, 1)
Write-Host ""
Write-Host "SUCCESS. Release $Version built:"
Write-Host "  folder: $Out"
Write-Host "  zip:    $releaseZip ($sizeMb MB)"
Write-Host ""
Write-Host "Before publishing it: extract that zip somewhere else, run its install.bat,"
Write-Host "and verify by ear that Kenshi speaks. Building is not verifying."
