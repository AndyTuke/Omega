# check-instrument-boundary.ps1 — guard: every instrument can sit in Omega Rack beside the others.
#
# Omega Rack links every instrument library into one binary with every product's Source/ on the
# include path (docs/design-plugin-family.md, "Build and packaging" and "Hosting instruments").
# That only works if each instrument stands alone. An instrument is a top-level folder whose
# CMakeLists.txt calls omega_add_plugin(... INSTRUMENT); a product is any omega_add_plugin folder.
# This script flags:
#   1. an instrument source (omega-<name>/Source/**) that includes another product's or omega-rack's
#      headers: an include naming that folder, climbing out of its own Source/ with "../", or a path
#      that exists only under another product's Source/ (it would compile in the rack, where every
#      Source/ is an include root, and fail in the product's own build);
#   2. a JucePlugin_* macro used outside <product>/Source/Plugin/PluginEntry.cpp and omega-rack/**
#      (those macros name the binary; one rack binary holds every instrument). Comments are ignored;
#   3. a header path repeated across include roots (omega-core/ and each product's Source/): with all
#      of them on the rack's include path, "Audio/Engine.h" in two products would silently resolve to
#      the wrong one. Compared without case, as Windows resolves them. Only headers are compared: a
#      .cpp is compiled by path, never found through an include root.
#
#   pwsh tests/scripts/check-instrument-boundary.ps1
#   pwsh tests/scripts/check-instrument-boundary.ps1 -Root <folder>   (another tree, for testing the checker)
#
# Exit code 0 = clean, 1 = one or more violations, 2 = setup error.

param([string]$Root)

$ErrorActionPreference = 'Stop'

$repoRoot = if ($Root) { (Resolve-Path -LiteralPath $Root).Path.TrimEnd('\', '/') } else { Split-Path -Parent (Split-Path -Parent $PSScriptRoot) }
$core     = Join-Path $repoRoot 'omega-core'
if (-not (Test-Path -LiteralPath $core)) {
    Write-Host "check-instrument-boundary: SETUP ERROR - omega-core not found at $core"
    exit 2
}

$sourceExtensions = @('*.h', '*.hpp', '*.inl', '*.cpp')
$headerExtensions = @('.h', '.hpp', '.inl')
$rackName = 'omega-rack'

function Get-Rel([string]$path) { $path.Substring($repoRoot.Length + 1) -replace '\\', '/' }

# Find the products, and which of them are instruments, from each top-level folder's CMakeLists.txt.
$products = @(); $instruments = @()
foreach ($dir in Get-ChildItem -LiteralPath $repoRoot -Directory) {
    $cm = Join-Path $dir.FullName 'CMakeLists.txt'
    if ($dir.Name -eq 'omega-core' -or -not (Test-Path -LiteralPath $cm)) { continue }
    $text = Get-Content -LiteralPath $cm -Raw
    # The whole omega_add_plugin( ... ) call, so a flag on a later line is still seen.
    $call = [regex]::Match($text, 'omega_add_plugin\s*\(([^)]*)\)')
    if (-not $call.Success) { continue }
    $products += $dir.Name
    # INSTRUMENT is a cmake_parse_arguments option: a bare, upper-case word among the call's arguments.
    # CMake keywords are case-sensitive, so match case-sensitively (-cmatch), after dropping quoted
    # strings and # comments, or omega-rack's "CLAP_FEATURES instrument" would make it an instrument.
    $callArgs = $call.Groups[1].Value -replace '"[^"]*"', '""' -replace '#[^\r\n]*', ''
    if ($callArgs -cmatch '(?<![\w-])INSTRUMENT(?![\w-])') { $instruments += $dir.Name }
}

$violations = New-Object System.Collections.Generic.List[string]

# A source file's lines with comments blanked out (line numbers kept), so prose about a macro or a
# path is never mistaken for a use of it. String literals are left alone.
function Get-CodeLines([string]$path) {
    $lines = [System.IO.File]::ReadAllLines($path)
    $inBlock = $false
    for ($i = 0; $i -lt $lines.Count; $i++) {
        $line = $lines[$i]; $out = ''
        $pos = 0
        # Walk the line, alternating between code and comment.
        while ($pos -lt $line.Length) {
            if ($inBlock) {
                $end = $line.IndexOf('*/', $pos)
                if ($end -lt 0) { $pos = $line.Length } else { $pos = $end + 2; $inBlock = $false }
            } else {
                $block = $line.IndexOf('/*', $pos); $lineC = $line.IndexOf('//', $pos)
                if ($lineC -ge 0 -and ($block -lt 0 -or $lineC -lt $block)) { $out += $line.Substring($pos, $lineC - $pos); $pos = $line.Length }
                elseif ($block -ge 0) { $out += $line.Substring($pos, $block - $pos); $pos = $block + 2; $inBlock = $true }
                else { $out += $line.Substring($pos); $pos = $line.Length }
            }
        }
        $lines[$i] = $out
    }
    return , $lines
}

# --- 1. Instruments include only themselves and omega-core ---
$otherRoots = @{}  # folder name -> its include root(s), for "exists only there"
foreach ($p in $products) { $otherRoots[$p] = @(Join-Path (Join-Path $repoRoot $p) 'Source') }
$rackDir = Join-Path $repoRoot $rackName
if (Test-Path -LiteralPath $rackDir) { $otherRoots[$rackName] = @((Join-Path $rackDir 'Source'), $rackDir) }

$instrumentFiles = 0
foreach ($inst in $instruments) {
    $own = Join-Path (Join-Path $repoRoot $inst) 'Source'
    if (-not (Test-Path -LiteralPath $own)) { continue }
    $ownFull = [System.IO.Path]::GetFullPath($own).TrimEnd('\') + '\'
    foreach ($f in Get-ChildItem -LiteralPath $own -Recurse -File -Include $sourceExtensions) {
        $instrumentFiles++
        $rel = Get-Rel $f.FullName
        $lines = Get-CodeLines $f.FullName
        for ($n = 0; $n -lt $lines.Count; $n++) {
            if ($lines[$n] -notmatch '^\s*#\s*include\s*["<]([^">]+)[">]') { continue }
            $inc = $Matches[1]; $where = "${rel}:$($n + 1)"

            # Names a foreign folder outright.
            $named = $false
            foreach ($other in $otherRoots.Keys) {
                if ($other -ne $inst -and ($inc -like "$other/*" -or $inc -like "*/$other/*")) {
                    $violations.Add("$where — instrument includes $other header: $inc"); $named = $true
                }
            }
            if ($named) { continue }

            # Climbs out of its own Source/.
            if ($inc -like '../*' -or $inc -like '*/../*') {
                $target = [System.IO.Path]::GetFullPath((Join-Path $f.DirectoryName $inc))
                if (-not $target.StartsWith($ownFull, [System.StringComparison]::OrdinalIgnoreCase)) {
                    $violations.Add("$where — include climbs out of ${inst}/Source: $inc")
                }
                continue
            }

            # Resolves locally (beside the file, its own Source/, omega-core): fine.
            $local = @((Join-Path $f.DirectoryName $inc), (Join-Path $own $inc), (Join-Path $core $inc))
            if (@($local | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf }).Count -gt 0) { continue }

            # Otherwise it is a system or JUCE header, unless it exists under another product or the rack.
            foreach ($other in $otherRoots.Keys) {
                if ($other -eq $inst) { continue }
                foreach ($r in $otherRoots[$other]) {
                    if (Test-Path -LiteralPath (Join-Path $r $inc) -PathType Leaf) {
                        $violations.Add("$where — include resolves only in ${other}: $inc"); break
                    }
                }
            }
        }
    }
}

# --- 2. JucePlugin_* only in each product's PluginEntry.cpp (and anywhere in omega-rack) ---
$scanFolders = @('omega-core') + @($products | Where-Object { $_ -ne $rackName })
$macroFiles = 0
foreach ($folder in $scanFolders) {
    foreach ($f in Get-ChildItem -LiteralPath (Join-Path $repoRoot $folder) -Recurse -File -Include $sourceExtensions) {
        $rel = Get-Rel $f.FullName
        if ($rel -like '*/Source/Plugin/PluginEntry.cpp') { continue }
        $macroFiles++
        $lines = Get-CodeLines $f.FullName
        for ($n = 0; $n -lt $lines.Count; $n++) {
            foreach ($m in [regex]::Matches($lines[$n], '\bJucePlugin_\w+')) {
                $violations.Add("${rel}:$($n + 1) — $($m.Value) outside PluginEntry.cpp (it names the binary, not the product)")
            }
        }
    }
}

# --- 3. No header path is repeated across include roots ---
$roots = [ordered]@{ 'omega-core' = $core }
foreach ($p in $products) {
    $src = Join-Path (Join-Path $repoRoot $p) 'Source'
    if (Test-Path -LiteralPath $src) { $roots["$p/Source"] = $src }
}
$seen = @{}  # lower-case relative path -> list of roots holding it
foreach ($name in $roots.Keys) {
    $rootDir = $roots[$name]
    foreach ($f in Get-ChildItem -LiteralPath $rootDir -Recurse -File) {
        if ($headerExtensions -notcontains $f.Extension.ToLowerInvariant()) { continue }
        $relPath = ($f.FullName.Substring($rootDir.Length + 1) -replace '\\', '/')
        $key = $relPath.ToLowerInvariant()
        if (-not $seen.ContainsKey($key)) { $seen[$key] = New-Object System.Collections.Generic.List[string] }
        $seen[$key].Add("$name/$relPath")
    }
}
foreach ($key in ($seen.Keys | Sort-Object)) {
    if ($seen[$key].Count -gt 1) { $violations.Add("header path repeated across include roots: $($seen[$key] -join ', ')") }
}

foreach ($v in $violations) { Write-Host "  $v" }
$status = if ($violations.Count -eq 0) { 'PASS' } else { 'FAIL' }
Write-Host ("check-instrument-boundary: $status ($($instruments.Count) instrument(s), $instrumentFiles instrument files, " +
            "$macroFiles files scanned for JucePlugin_, $($seen.Count) headers, $($violations.Count) violation(s))")
if ($violations.Count -gt 0) { exit 1 }
exit 0
