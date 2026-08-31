# Walking Through the Black - P0-6: build the offline map of Kenshi's UI.
#
# Parses every data\gui\layout\*.layout into a structured inventory of screens
# and widgets. This is the map Phase 1 is planned against, and it is produced
# WITHOUT running the game or touching the binary: the layouts are plain XML
# with named widgets, which is the structural advantage Kenshi's MyGUI UI gives
# us (the equivalent of having the DOM in front of you).
#
# What it can and cannot know, so nobody is misled by the output:
#   - It sees every widget DECLARED in a layout, with its name, type, static
#     caption and position.
#   - It does NOT see anything the game builds at runtime: inventory items,
#     the 23 skills, squad members, dialogue lines. Those are injected into the
#     empty named containers this tool reports as "anchors" -- knowing which
#     container to walk at runtime is precisely what the anchors are for.
#   - It does NOT know semantics. The UI logic is hardcoded in C++.
#
# The output is a DEVELOPMENT artefact and lives in reference\ (gitignored):
# it is derived from copyrighted game data. The mod itself must never ship game
# strings -- at runtime it reads the caption already rendered by MyGUI, which is
# this project's standing rule.

[CmdletBinding()]
param(
    [string]$GameFolder,
    [string]$OutputFolder,
    # Widgets whose absolute Y differs by less than this are treated as the same
    # row for reading order. 2% of screen height; tune by ear later.
    [double]$RowBand = 0.02
)

. "$PSScriptRoot\_kenshi.ps1"

$Repo = Split-Path $PSScriptRoot -Parent
if (-not $OutputFolder) { $OutputFolder = Join-Path $Repo 'reference\ui-map' }

# MyGUI widget type -> the word a screen reader should say. Twelve types cover
# the whole corpus, so this is a closed vocabulary, not a guess.
$RoleOf = @{
    'Button'      = 'button'
    'EditBox'     = 'edit box'
    'ComboBox'    = 'combo box'
    'ListBox'     = 'list'
    'TabItem'     = 'tab'
    'TabControl'  = 'tab bar'
    'ItemBox'     = 'item grid'
    'ProgressBar' = 'progress bar'
    'TextBox'     = 'text'
    'ImageBox'    = 'image'
    'ScrollView'  = 'scroll area'
    'Window'       = 'window'
    'Widget'       = 'panel'
    # Alias heredados de MyGUI 3.0 que Kenshi aun usa en pantallas antiguas.
    'StaticText'   = 'text'
    'Edit'         = 'edit box'
    'StaticImage'  = 'image'
    'List'         = 'list'
    'MultiListBox' = 'table'
    'ScrollBar'    = 'scroll bar'
    'VScroll'      = 'scroll bar'
    'HScroll'      = 'scroll bar'
}
$Interactive = @('Button', 'EditBox', 'ComboBox', 'ListBox', 'TabItem', 'TabControl',
                 'ItemBox', 'ScrollView', 'ScrollBar', 'HScroll', 'VScroll',
                 'Edit', 'List', 'MultiListBox')

function Get-Role {
    param([string]$Type)
    if ($RoleOf.ContainsKey($Type)) { return $RoleOf[$Type] }
    return $Type.ToLowerInvariant()
}

# position_real is "x y w h" as fractions OF THE PARENT, so absolute position
# accumulates down the tree. 40 widgets in the corpus use pixel `position`
# instead; those are flagged and keep their document order.
function Read-Widget {
    param($Node, $ParentBox, [int]$Depth, [string]$Screen, [int]$Order, $Sink)

    $props = @{}
    foreach ($p in $Node.SelectNodes('Property')) {
        if ($p.key) { $props[[string]$p.key] = [string]$p.value }
    }

    $box = @{ x = $ParentBox.x; y = $ParentBox.y; w = $ParentBox.w; h = $ParentBox.h }
    $positioned = $false
    $realPos = $Node.GetAttribute('position_real')
    if ($realPos) {
        $n = @($realPos -split '\s+' | Where-Object { $_ -ne '' })
        if ($n.Count -eq 4) {
            $rx = ConvertTo-Double $n[0]; $ry = ConvertTo-Double $n[1]
            $rw = ConvertTo-Double $n[2]; $rh = ConvertTo-Double $n[3]
            $box = @{
                x = $ParentBox.x + ($rx * $ParentBox.w)
                y = $ParentBox.y + ($ry * $ParentBox.h)
                w = $rw * $ParentBox.w
                h = $rh * $ParentBox.h
            }
            $positioned = $true
        }
    }

    $type     = [string]$Node.GetAttribute('type')
    $name     = [string]$Node.GetAttribute('name')
    $children = @($Node.SelectNodes('Widget'))

    $caption = $null
    foreach ($key in @('Caption', 'Widget_Caption')) {
        if ($props.ContainsKey($key) -and $props[$key].Trim()) { $caption = $props[$key].Trim(); break }
    }

    $record = [pscustomobject]@{
        screen      = $Screen
        depth       = $Depth
        order       = $Order
        type        = $type
        name        = $name
        role        = Get-Role $type
        caption     = $caption
        skin        = [string]$Node.GetAttribute('skin')
        x           = [math]::Round($box.x, 4)
        y           = [math]::Round($box.y, 4)
        w           = [math]::Round($box.w, 4)
        h           = [math]::Round($box.h, 4)
        positioned  = $positioned
        children    = $children.Count
        interactive = ($Interactive -contains $type)
        # An empty named container is where the game injects what it builds at
        # runtime. These are the addresses Phase 1 will walk.
        anchor      = ($type -eq 'Widget' -and $name -and $children.Count -eq 0)
        visible     = -not ($props.ContainsKey('Visible') -and $props['Visible'] -eq 'false')
        needKey     = ($props.ContainsKey('NeedKey') -and $props['NeedKey'] -eq 'true')
    }
    [void]$Sink.Add($record)

    $i = 0
    foreach ($child in $children) {
        $Order = Read-Widget -Node $child -ParentBox $box -Depth ($Depth + 1) `
                             -Screen $Screen -Order ($Order + 1) -Sink $Sink
        $i++
    }
    return $Order
}

try {
    if (-not $GameFolder) { $GameFolder = Resolve-GameFolder }
    Write-Ok "Reading layouts from: $GameFolder"

    $layoutDir = Join-Path $GameFolder 'data\gui\layout'
    if (-not (Test-Path -LiteralPath $layoutDir)) { throw "No layout folder at $layoutDir" }

    $files = @(Get-ChildItem -LiteralPath $layoutDir -Filter '*.layout' | Sort-Object Name)
    if ($files.Count -eq 0) { throw "No .layout files in $layoutDir" }

    $all     = New-Object System.Collections.ArrayList
    $screens = New-Object System.Collections.ArrayList

    foreach ($file in $files) {
        $doc = New-Object System.Xml.XmlDocument
        $doc.Load($file.FullName)          # handles the BOM these files carry

        $sink = New-Object System.Collections.ArrayList
        foreach ($root in $doc.DocumentElement.SelectNodes('Widget')) {
            [void](Read-Widget -Node $root -ParentBox @{ x = 0.0; y = 0.0; w = 1.0; h = 1.0 } `
                               -Depth 0 -Screen $file.Name -Order 0 -Sink $sink)
        }

        $rootWidget = @($sink | Where-Object { $_.depth -eq 0 })[0]
        $named      = @($sink | Where-Object { $_.name })
        $anchors    = @($sink | Where-Object { $_.anchor })

        # Heuristic, and labelled as such in the report: a Window is a real
        # window; anything tiny is a per-item template the game instantiates N
        # times; the rest are full-screen panels.
        $kind = 'panel'
        if ($rootWidget -and $rootWidget.type -eq 'Window') { $kind = 'window' }
        elseif ($sink.Count -le 6) { $kind = 'template' }

        [void]$screens.Add([pscustomobject]@{
            file     = $file.Name
            kind     = $kind
            title    = if ($rootWidget) { $rootWidget.caption } else { $null }
            widgets  = $sink.Count
            named    = $named.Count
            anchors  = $anchors.Count
            captions = @($sink | Where-Object { $_.caption }).Count
        })
        foreach ($r in $sink) { [void]$all.Add($r) }
    }

    if (-not (Test-Path -LiteralPath $OutputFolder)) {
        New-Item -ItemType Directory -Path $OutputFolder -Force | Out-Null
    }

    # --- Machine-readable ---------------------------------------------------
    $json = Join-Path $OutputFolder 'layouts.json'
    [pscustomobject]@{
        generated = (Get-Date).ToString('s')
        game      = $GameFolder
        screens   = $screens
        widgets   = $all
    } | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $json -Encoding UTF8

    # --- Human-readable: the Phase 1 checklist ------------------------------
    $md = New-Object System.Text.StringBuilder
    [void]$md.AppendLine("# Mapa de la UI de Kenshi")
    [void]$md.AppendLine()
    [void]$md.AppendLine("Generado por ``tools\map-layouts.ps1`` el $((Get-Date).ToString('yyyy-MM-dd HH:mm')).")
    [void]$md.AppendLine("**Artefacto de desarrollo, derivado de datos del juego. No se publica ni se distribuye.**")
    [void]$md.AppendLine()
    [void]$md.AppendLine("Solo contiene lo **declarado** en los ``.layout``. Nada de lo que el juego")
    [void]$md.AppendLine("construye en runtime (objetos, habilidades, escuadras, diálogo) aparece aquí:")
    [void]$md.AppendLine("eso se inyecta en los contenedores marcados como **ancla**.")
    [void]$md.AppendLine()

    $totW = $all.Count
    $totN = @($all | Where-Object { $_.name }).Count
    $totA = @($all | Where-Object { $_.anchor }).Count
    $totI = @($all | Where-Object { $_.interactive }).Count
    [void]$md.AppendLine("| | |")
    [void]$md.AppendLine("|---|---|")
    [void]$md.AppendLine("| Pantallas | $($screens.Count) |")
    [void]$md.AppendLine("| Widgets | $totW |")
    [void]$md.AppendLine("| Con nombre | $totN |")
    [void]$md.AppendLine("| Interactivos | $totI |")
    [void]$md.AppendLine("| Anclas de runtime | $totA |")
    [void]$md.AppendLine()

    [void]$md.AppendLine("## Inventario")
    [void]$md.AppendLine()
    [void]$md.AppendLine("| Pantalla | Tipo | Título | Widgets | Con nombre | Anclas |")
    [void]$md.AppendLine("|---|---|---|---:|---:|---:|")
    foreach ($s in ($screens | Sort-Object -Property @{Expression='widgets';Descending=$true})) {
        $t = if ($s.title) { $s.title } else { '' }
        [void]$md.AppendLine("| ``$($s.file)`` | $($s.kind) | $t | $($s.widgets) | $($s.named) | $($s.anchors) |")
    }
    [void]$md.AppendLine()

    [void]$md.AppendLine("## Pantalla por pantalla")
    [void]$md.AppendLine()
    [void]$md.AppendLine("El **orden de lectura** es una primera propuesta calculada de las posiciones")
    [void]$md.AppendLine("declaradas (arriba abajo, izquierda a derecha, banda de fila $RowBand).")
    [void]$md.AppendLine("Es el punto de partida del cursor de teclado, y se afina de oído.")
    [void]$md.AppendLine()

    foreach ($s in ($screens | Sort-Object -Property @{Expression='widgets';Descending=$true})) {
        $rows = @($all | Where-Object { $_.screen -eq $s.file })
        [void]$md.AppendLine("### $($s.file)")
        [void]$md.AppendLine()
        $t = if ($s.title) { " — «$($s.title)»" } else { '' }
        [void]$md.AppendLine("*$($s.kind)$t · $($s.widgets) widgets, $($s.named) con nombre, $($s.anchors) anclas*")
        [void]$md.AppendLine()

        # Only what a screen reader would ever voice or land on.
        $useful = @($rows | Where-Object { $_.depth -gt 0 -and ($_.interactive -or $_.caption -or $_.anchor) })
        if ($useful.Count -gt 0) {
            [void]$md.AppendLine('```')
            $ordered = $useful | Sort-Object `
                @{ Expression = { [math]::Floor($_.y / $RowBand) } }, `
                @{ Expression = { $_.x } }
            $i = 1
            foreach ($w in $ordered) {
                $mark = if ($w.anchor) { '[ancla]' } elseif (-not $w.positioned) { '[px?]  ' } else { '       ' }
                $nm   = if ($w.name) { $w.name } else { '(sin nombre)' }
                $cap  = if ($w.caption) { " `"$($w.caption)`"" } else { '' }
                [void]$md.AppendLine(("{0,3}. {1} {2,-13} {3,-28}{4}" -f $i, $mark, $w.role, $nm, $cap))
                $i++
            }
            [void]$md.AppendLine('```')
        }
        else {
            [void]$md.AppendLine("*(nada que anunciar: solo estructura)*")
        }
        [void]$md.AppendLine()
    }

    $report = Join-Path $OutputFolder 'screens.md'
    Set-Content -LiteralPath $report -Value $md.ToString() -Encoding UTF8

    Write-Ok "$($screens.Count) screens, $totW widgets ($totN named, $totI interactive, $totA runtime anchors)."
    Write-Ok "Wrote $json"
    Write-Ok "Wrote $report"

    $noPos = @($all | Where-Object { -not $_.positioned -and $_.depth -gt 0 }).Count
    if ($noPos -gt 0) {
        Write-Warn "$noPos widgets use pixel 'position' instead of 'position_real'; their reading order is approximate."
    }
}
catch {
    Write-Host ""
    Write-Err $_.Exception.Message
    Write-Err $_.ScriptStackTrace
    exit 1
}
