# Explicit recovery of legacy marker lists into a shared campaign.
# Called only by dev-install.ps1. Never reads or writes Kenshi save files.
function Restore-MarkerCampaign {
    param([string]$ModFolder, [string]$PlanPath)

    $plan = Get-Content -LiteralPath $PlanPath -Raw | ConvertFrom-Json
    if ($plan.campaign -cnotmatch '^campaign:[0-9a-f]{32}$') { throw 'Invalid marker campaign ID.' }
    $folder = Join-Path $ModFolder 'markers'
    $entries = @($plan.source) + @($plan.targets)
    $loaded = @()
    foreach ($entry in $entries) {
        if ($entry.file -cnotmatch '^[0-9a-f]{1,16}\.dat$') { throw 'Invalid legacy marker filename.' }
        $path = Join-Path $folder $entry.file
        if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $entry.sha256) {
            throw "Marker list changed since review: $path"
        }
        $bytes = [IO.File]::ReadAllBytes($path)
        $stream = New-Object IO.MemoryStream(,$bytes)
        $reader = New-Object IO.BinaryReader($stream)
        try {
            if ($reader.ReadUInt32() -ne 0x314d5457) { throw 'Invalid legacy marker header.' }
            $key = Read-MarkerText $reader
            $bodyAt = [int]$stream.Position
            $count = $reader.ReadUInt32()
            if ($count -gt 100000) { throw 'Invalid marker count.' }
            $seen = @{}
            for ($i = 0; $i -lt $count; $i++) {
                $handle = Read-MarkerText $reader
                $null = Read-MarkerText $reader
                $null = Read-MarkerText $reader
                $tag = $reader.ReadUInt32()
                if (-not $handle -or $seen.ContainsKey($handle) -or $tag -lt 1 -or $tag -gt 3) {
                    throw 'Invalid or duplicate marker.'
                }
                $seen[$handle] = $true
            }
            if ($stream.Position -ne $stream.Length) { throw 'Unexpected marker data.' }
            if ((Get-MarkerFilename $key) -cne $entry.file) { throw 'Marker key does not match filename.' }
            $loaded += @{ Key = $key; Bytes = $bytes; BodyAt = $bodyAt; Count = $count; File = $entry.file }
        }
        finally { $reader.Dispose(); $stream.Dispose() }
    }
    $source = $loaded[0]
    $groupFile = Get-MarkerFilename $plan.campaign
    $outputs = @()
    $stream = New-Object IO.MemoryStream
    $writer = New-Object IO.BinaryWriter($stream)
    try {
        $writer.Write([uint32]0x314d5457)
        Write-MarkerText $writer $plan.campaign
        $writer.Write($source.Bytes, $source.BodyAt, ($source.Bytes.Length - $source.BodyAt))
        $outputs += @{ File = $groupFile; Bytes = $stream.ToArray() }
    }
    finally { $writer.Dispose(); $stream.Dispose() }
    foreach ($entry in $loaded) {
        $stream = New-Object IO.MemoryStream
        $writer = New-Object IO.BinaryWriter($stream)
        try {
            $writer.Write([uint32]0x314c5457)
            Write-MarkerText $writer $entry.Key
            Write-MarkerText $writer $plan.campaign
            $outputs += @{ File = ($entry.File + '.link'); Bytes = $stream.ToArray() }
        }
        finally { $writer.Dispose(); $stream.Dispose() }
    }
    # Validate all destinations before creating anything. Existing data is
    # accepted only byte-for-byte, so retrying an interrupted recovery is safe.
    foreach ($output in $outputs) {
        $path = Join-Path $folder $output.File
        if ((Test-Path -LiteralPath $path) -and
            [Convert]::ToBase64String([IO.File]::ReadAllBytes($path)) -cne
            [Convert]::ToBase64String($output.Bytes)) { throw "Recovery destination already differs: $path" }
    }
    foreach ($output in $outputs) {
        $path = Join-Path $folder $output.File
        if (-not (Test-Path -LiteralPath $path)) {
            $temporary = "$path.recovery.tmp"
            [IO.File]::WriteAllBytes($temporary, $output.Bytes)
            [IO.File]::Move($temporary, $path)
        }
    }
    $manifest = @{
        campaign = $plan.campaign; source = $plan.source; targets = @($plan.targets)
        originalsPreserved = $true
        created = @($outputs | ForEach-Object {
            @{ file = $_.File; sha256 = (Get-FileHash -LiteralPath (Join-Path $folder $_.File) -Algorithm SHA256).Hash }
        })
    }
    $manifestPath = Join-Path $folder ($groupFile + '.recovery.json')
    if (-not (Test-Path -LiteralPath $manifestPath)) {
        $manifest | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $manifestPath -Encoding UTF8
    }
    Write-Ok "Recovered $($source.Count) markers into $($plan.campaign); original lists preserved."
}

function Read-MarkerText {
    param([IO.BinaryReader]$Reader)
    $length = $Reader.ReadUInt32()
    if ($length -gt 32768) { throw 'Invalid marker string length.' }
    $bytes = $Reader.ReadBytes([int]$length)
    if ($bytes.Length -ne $length) { throw 'Truncated marker string.' }
    return [Text.Encoding]::UTF8.GetString($bytes)
}

function Write-MarkerText {
    param([IO.BinaryWriter]$Writer, [string]$Text)
    $bytes = [Text.Encoding]::UTF8.GetBytes($Text)
    $Writer.Write([uint32]$bytes.Length)
    $Writer.Write($bytes)
}

function Get-MarkerFilename {
    param([string]$Key)
    $hash = [Numerics.BigInteger]::Parse('14695981039346656037')
    $modulus = [Numerics.BigInteger]::Pow(2, 64)
    foreach ($byte in [Text.Encoding]::UTF8.GetBytes($Key)) {
        $hash = (($hash -bxor [Numerics.BigInteger]$byte) * [Numerics.BigInteger]1099511628211) % $modulus
    }
    return ([uint64]$hash).ToString('x') + '.dat'
}
