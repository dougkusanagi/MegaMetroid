param([string]$Sgdk = $env:GDK, [string]$Java = 'java', [switch]$SmokeTest, [string]$Define, [string]$OutDir, [string]$Name)
$ErrorActionPreference = 'Stop'
if (!$Sgdk) { $Sgdk = 'D:/apps/sgdk' }
if (!(Test-Path -LiteralPath "$Sgdk/md.ld")) { throw 'Set -Sgdk or GDK to your SGDK installation.' }
Push-Location (Split-Path $PSScriptRoot -Parent)
try {
    if ($SmokeTest) {
        # Generate the ROM's animation expectations from the versioned original traces.
        python scripts/sm_reference_cache.py check
        if ($LASTEXITCODE -ne 0) { throw 'Saved reference validation failed.' }
    }
    # Defines change objects without changing their sources; give each define a stable object directory.
    if ($Define) {
        $sha256 = [System.Security.Cryptography.SHA256]::Create()
        try {
            $variantHash = [BitConverter]::ToString($sha256.ComputeHash([Text.Encoding]::UTF8.GetBytes($Define))).Replace('-', '').Substring(0, 12).ToLowerInvariant()
        } finally { $sha256.Dispose() }
    }
    $out = if ($OutDir) { $OutDir } elseif ($Define) { "out/variants/$variantHash" } elseif ($SmokeTest) { 'out/smoke' } else { 'out' }
    $extra = @()
    if ($SmokeTest) { $extra += '--smoke' }
    if ($Define) { $extra += "--define=$Define" }
    python scripts/build_rom.py --sgdk $Sgdk --java $Java --out $out @extra
    if ($LASTEXITCODE -ne 0) { throw 'SGDK build failed.' }
    New-Item -ItemType Directory -Force tests/out | Out-Null
    if ($SmokeTest) {
        Copy-Item -LiteralPath "$out/rom.bin" -Destination tests/out/smoke.bin
        Copy-Item -LiteralPath "$out/symbol.txt" -Destination tests/out/symbol.txt
    } elseif ($Define) {
        Copy-Item -LiteralPath "$out/rom.bin" -Destination tests/out/variant.bin
    }
    $downloads = Join-Path $HOME 'Downloads'
    if ($SmokeTest -or $Define) {
        $downloads = Join-Path $downloads 'MegaMetroid-testes'
    } elseif (Select-String -LiteralPath "$out/symbol.txt" -SimpleMatch 'mm_smoke_finish' -Quiet) {
        throw 'A ROM de teste nao pode substituir a ROM para jogar.'
    }
    New-Item -ItemType Directory -Force -Path $downloads | Out-Null
    $name = if ($SmokeTest) { 'MegaMetroid-smoke.bin' } elseif ($Define -and $Name) { "MegaMetroid-$Name.bin" } elseif ($Define) { "MegaMetroid-$variantHash.bin" } else { 'MegaMetroid.bin' }
    Copy-Item -LiteralPath "$out/rom.bin" -Destination (Join-Path $downloads $name)
    Write-Output "ROM: $out/rom.bin"
} finally { Pop-Location }
