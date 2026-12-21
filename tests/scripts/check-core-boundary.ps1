# check-core-boundary.ps1 — guard: omega-core never depends on a plugin.
#
# Plugins link omega-core, never the reverse (CLAUDE.md, "Critical architectural rules"). A plugin
# is any top-level folder whose CMakeLists.txt calls omega_add_plugin. For each one this script
# flags, in every omega-core source file:
#   - an #include that names the plugin's folder or climbs out of omega-core with "../";
#   - a use of the plugin's namespace, omega::<name>:: (folder name without a leading "omega-",
#     with "-" turned into "_").
#
#   pwsh tests/scripts/check-core-boundary.ps1
#
# Exit code 0 = clean, 1 = one or more violations, 2 = setup error.

$ErrorActionPreference = 'Stop'

$repoRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$core     = Join-Path $repoRoot 'omega-core'
if (-not (Test-Path -LiteralPath $core)) {
    Write-Host "check-core-boundary: SETUP ERROR - omega-core not found at $core"
    exit 2
}

# Find the plugin folders: top-level folders whose CMakeLists.txt declares a plugin.
$plugins = @(Get-ChildItem -LiteralPath $repoRoot -Directory | Where-Object {
    $cm = Join-Path $_.FullName 'CMakeLists.txt'
    $_.Name -ne 'omega-core' -and (Test-Path -LiteralPath $cm) -and
        ((Get-Content -LiteralPath $cm -Raw) -match 'omega_add_plugin\s*\(')
} | ForEach-Object { $_.Name })

$violations = New-Object System.Collections.Generic.List[string]
$files = @(Get-ChildItem -LiteralPath $core -Recurse -File -Include *.h, *.hpp, *.cpp)

# Scan each omega-core source line for an include or namespace that belongs to a plugin.
foreach ($f in $files) {
    $rel = $f.FullName.Substring($repoRoot.Length + 1) -replace '\\', '/'
    $n = 0
    foreach ($line in [System.IO.File]::ReadAllLines($f.FullName)) {
        $n++
        if ($line -match '^\s*#\s*include\s*["<]([^">]+)[">]') {
            $inc = $Matches[1]
            if ($inc -like '../*' -or $inc -like '*/../*') {
                $violations.Add("${rel}:${n} — include climbs out of omega-core: $inc")
            }
            foreach ($p in $plugins) {
                if ($inc -like "$p/*") { $violations.Add("${rel}:${n} — includes plugin header: $inc") }
            }
        }
        foreach ($p in $plugins) {
            $ns = ($p -replace '^omega-', '') -replace '-', '_'
            if ($line -match "\bomega::$ns::") { $violations.Add("${rel}:${n} — names plugin namespace omega::${ns}::") }
        }
    }
}

foreach ($v in $violations) { Write-Host "  $v" }
$status = if ($violations.Count -eq 0) { 'PASS' } else { 'FAIL' }
Write-Host "check-core-boundary: $status ($($files.Count) omega-core files, $($plugins.Count) plugin(s), $($violations.Count) violation(s))"
if ($violations.Count -gt 0) { exit 1 }
exit 0
