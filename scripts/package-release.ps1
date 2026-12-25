# Packages the Release build of every Omega product into one zip each, in <OutDir>:
#   Omega-DFAM-Windows.zip, Omega-Mother-32-Windows.zip, Omega-Subharmonicon-Windows.zip,
#   Omega-Labyrinth-Windows.zip, Omega-SDS-3-Windows.zip, Omega-Rack-Windows.zip
# Each holds the VST3 bundle, the CLAP file, the Standalone app, an install note and the licence files,
# and the product's user manual where it has one (docs/<product>/<name> User Manual.docx).
# The zip names carry no version so a "latest release" download link never changes; the version is
# in the GitHub release tag and in each plugin's top-right stamp.
# Used by .github/workflows/release.yml and runnable locally after `cmake --build build --config Release`.
param(
    [string] $BuildDir = "build",
    [string] $OutDir   = "dist"
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot

# folder = the product's directory and target; name = its PRODUCT_NAME, which names the built files;
# docs = its folder under docs/, where a user manual is looked for.
$products = @(
    @{ folder = "omega-dfam";          name = "Omega DFAM";          zip = "Omega-DFAM";          docs = "dfam" },
    @{ folder = "omega-mother32";      name = "Omega Mother-32";     zip = "Omega-Mother-32";     docs = "mother32" },
    @{ folder = "omega-subharmonicon"; name = "Omega Subharmonicon"; zip = "Omega-Subharmonicon"; docs = "subharmonicon" },
    @{ folder = "omega-labyrinth";     name = "Omega Labyrinth";     zip = "Omega-Labyrinth";     docs = "labyrinth" },
    @{ folder = "omega-sds3";          name = "Omega SDS-3";         zip = "Omega-SDS-3";         docs = "sds3" },
    @{ folder = "omega-rack";          name = "Omega Rack";          zip = "Omega-Rack";          docs = "rack" }
)

$version = "{0}.0.{1}" -f (Get-Content "$root/version.txt" -Raw).Trim(), (Get-Content "$root/build_number.txt" -Raw).Trim()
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
$($p.name) v$version (Windows, 64-bit)

Install
  VST3        copy "$($p.name).vst3" into  C:\Program Files\Common Files\VST3
  CLAP        copy "$($p.name).clap" into  C:\Program Files\Common Files\CLAP
  Standalone  run "$($p.name).exe" from anywhere; no install needed.
Then rescan plug-ins in your DAW.

Standalone app: open Options > Audio/MIDI Settings, pick your audio output and tick
your MIDI keyboard. The sequencers run from their own clock when no host is playing.

Unofficial fan project, not made by or connected with Moog Music, Simmons or Behringer.
Source and the manual links: https://github.com/AndyTuke/Omega
"@ | Set-Content -Encoding utf8 (Join-Path $dir "Read me.txt")

    $zip = Join-Path $OutDir "$($p.zip)-Windows.zip"
    if (Test-Path $zip) { Remove-Item -Force $zip }
    Compress-Archive -Path "$dir/*" -DestinationPath $zip
    Write-Host "Packaged $zip"
}
Remove-Item -Recurse -Force $staging
