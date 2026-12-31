# Packages the Release build of every Omega product into one zip each, in <OutDir>, named after the
# product: "Omega Rack" becomes Omega-Rack-Windows.zip. The names come from product-names.json.
# Each holds the VST3 bundle, the CLAP file, the Standalone app, an install note and the licence files,
# and the product's user manual where it has one (docs/<product>/<name> User Manual.docx).
# The zip names carry no version so a "latest release" download link never changes; the version is
# in each zip's Read me.txt and in each plugin's top-right stamp.
# Used by .github/workflows/release.yml and runnable locally after `cmake --build build --config Release`.
param(
    [string] $BuildDir = "build",
    [string] $OutDir   = "dist",
    [string[]] $Only   = @()   # devices as in versions.json; none: all of them
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot

# folder = the product's directory and target; name = its product name, which names the built files;
# docs = its folder under docs/, where a user manual is looked for.
# A zip for other people carries the shared names, never this PC's own names or pictures (cmake/ProductNames.cmake,
# cmake/OmegaPlugin.cmake).
if (((Test-Path "$root/product-names.local.json") -or (Test-Path "$root/omega-*/Source/UI/Art/Local/*")) -and
    -not (Select-String -Path "$BuildDir/CMakeCache.txt" -Pattern '^OMEGA_LOCAL_NAMES:BOOL=OFF' -Quiet)) {
    throw "$BuildDir has this PC's own names or pictures. Build elsewhere with: cmake -B build-shared -DOMEGA_LOCAL_NAMES=OFF"
}
$names = Get-Content "$root/product-names.json" -Raw | ConvertFrom-Json
$products = foreach ($entry in $names.PSObject.Properties) {
    if ($Only.Count -gt 0 -and $entry.Name -notin $Only) { continue }
    @{ folder = "omega-$($entry.Name)"; name = $entry.Value.name; zip = $entry.Value.name -replace ' ', '-'; docs = $entry.Name }
}

$versions = Get-Content "$root/versions.json" -Raw | ConvertFrom-Json # each device has its own
$staging = Join-Path $OutDir "staging"
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
if (Test-Path $staging) { Remove-Item -Recurse -Force $staging }

foreach ($p in $products) {
    $art   = Join-Path $BuildDir "$($p.folder)/$($p.folder)_artefacts/Release"
    $files = @("$art/VST3/$($p.name).vst3", "$art/CLAP/$($p.name).clap", "$art/Standalone/$($p.name).exe")
    foreach ($f in $files) {
        if (-not (Test-Path $f)) { throw "Missing Release artefact: $f (build the Release configuration first)" }
    }

    $dir = Join-Path $staging $p.zip
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    foreach ($f in $files) { Copy-Item $f $dir -Recurse }
    Copy-Item "$root/LICENSE", "$root/THIRD_PARTY_NOTICES.txt", "$root/SOURCE.txt" $dir
    $manual = Join-Path $root "docs/$($p.docs)/$($p.name) User Manual.docx"
    if (Test-Path -LiteralPath $manual) { Copy-Item -LiteralPath $manual $dir }

    @"
$($p.name) v$($versions.($p.docs)) (Windows, 64-bit)

Install
  VST3        copy "$($p.name).vst3" into  C:\Program Files\Common Files\VST3
  CLAP        copy "$($p.name).clap" into  C:\Program Files\Common Files\CLAP
  Standalone  run "$($p.name).exe" from anywhere; no install needed.
Then rescan plug-ins in your DAW.

Standalone app: open Options > Audio/MIDI Settings, pick your audio output and tick
your MIDI keyboard. The sequencers run from their own clock when no host is playing.

Unofficial fan project, not made by or connected with Moog Music, Behringer,
Sequential, ARP, Pearl, Simmons, Korg, Roland, Linn, Oberheim, Cre8audio
or OXI Instruments.
Source and the manual links: https://github.com/AndyTuke/Omega
"@ | Set-Content -Encoding utf8 (Join-Path $dir "Read me.txt")

    $zip = Join-Path $OutDir "$($p.zip)-Windows.zip"
    if (Test-Path $zip) { Remove-Item -Force $zip }
    Compress-Archive -Path "$dir/*" -DestinationPath $zip
    Write-Host "Packaged $zip"
}
Remove-Item -Recurse -Force $staging
