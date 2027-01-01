# check-shared-code.ps1 — guard: shared code is compiled once, and knows nothing of the program it is in.
#
# JUCE and omega-core are libraries every plugin, test and preview links (docs/design-plugin-family.md, "Build and
# packaging"). Nothing else would report a slip: it still builds, only slower, or with two lists of JUCE settings that
# differ. This script flags:
#   1. a juce::juce_* module named in a CMake file outside omega-core/CMakeLists.txt, or linked without its "juce::"
#      (the juce_recommended_* targets hold only flags). cmake/OmegaPlugin.cmake may name juce_audio_plugin_client,
#      to take it off, but not link it;
#   2. a JUCE_* compile definition set outside omega-core/CMakeLists.txt. cmake/OmegaPlugin.cmake may set
#      JUCE_MODULE_AVAILABLE_juce_audio_plugin_client;
#   3. JUCE_STANDALONE_APPLICATION, OMEGA_BUILD_* or OmegaBuildStamp.h in omega-core or a product's Source: only
#      cmake/BuildVersion.cpp.in, compiled once into each plugin, may know them.
# Comments are ignored.
#
#   pwsh tests/scripts/check-shared-code.ps1
#
# Exit code 0 = clean, 1 = one or more violations, 2 = setup error.

$ErrorActionPreference = 'Stop'

$repoRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if (-not (Test-Path -LiteralPath (Join-Path $repoRoot 'omega-core/CMakeLists.txt'))) {
    Write-Host "check-shared-code: SETUP ERROR - omega-core/CMakeLists.txt not found in $repoRoot"
    exit 2
}

$violations = New-Object System.Collections.Generic.List[string]

# Blanks the comments and keeps the line breaks, so that line numbers stay right. Strings are matched first, so that a
# comment mark inside one is left alone.
$cmakeComment = [regex] '(?s)(?<keep>"(?:\\.|[^"\\])*")|#\[(?<eq>=*)\[.*?\]\k<eq>\]|#[^\n]*'
$cppComment   = [regex] '(?s)(?<keep>"(?:\\.|[^"\\\n])*"|''(?:\\.|[^''\\\n])+'')|/\*.*?\*/|//[^\n]*'
function Remove-Comment([string] $text, [regex] $pattern) {
    $pattern.Replace($text, { param($m) if ($m.Groups['keep'].Success) { $m.Value } else { $m.Value -replace '[^\n]', ' ' } })
}
function Add-Violation([string] $file, [string] $text, [int] $at, [string] $what) {
    $line = $text.Substring(0, $at).Split("`n").Count
    $violations.Add("${file}:${line} — $what")
}
function Get-RelativePath($file) { $file.FullName.Substring($repoRoot.Length + 1) -replace '\\', '/' }

# Our own CMake files: not build trees, vendored code, or the JUCE checkout GitHub's machine keeps in the repo folder.
$folders = @(Get-ChildItem -LiteralPath $repoRoot -Directory | Where-Object { $_.Name -notmatch '^(\..*|build.*|ThirdParty|JUCE)$' })
$cmakeFiles = @(Get-ChildItem -LiteralPath $repoRoot -File) + @($folders | ForEach-Object { Get-ChildItem -LiteralPath $_.FullName -Recurse -File }) |
    Where-Object { $_.Name -eq 'CMakeLists.txt' -or $_.Extension -eq '.cmake' }

# A command and everything in its brackets, which may hold brackets and strings.
$command = [regex] '(?s)\b(?<name>\w+)\s*\((?<args>(?>"(?:\\.|[^"\\])*"|[^()"]+|(?<open>\()|(?<-open>\)))*(?(open)(?!)))\)'

# Rules 1 and 2, in every CMake file but the one that builds the libraries.
foreach ($f in $cmakeFiles) {
    $rel = Get-RelativePath $f
    if ($rel -eq 'omega-core/CMakeLists.txt') { continue }
    $isPluginHelper = $rel -eq 'cmake/OmegaPlugin.cmake'
    $text = Remove-Comment ([System.IO.File]::ReadAllText($f.FullName)) $cmakeComment

    foreach ($m in [regex]::Matches($text, 'juce::(?!juce_recommended_)(juce_\w+)')) {
        if ($isPluginHelper -and $m.Groups[1].Value -eq 'juce_audio_plugin_client') { continue } # linking it is caught below
        Add-Violation $rel $text $m.Index "names JUCE module $($m.Value); link omega-core or omega-juce"
    }
    foreach ($c in $command.Matches($text)) {
        $name = $c.Groups['name'].Value.ToLowerInvariant(); $inside = $c.Groups['args']
        if ($name -match 'link_libraries$') {
            $linked = if ($isPluginHelper) { '(?<![\w:])(?:juce::)?juce_audio_plugin_client\b|(?<![\w:])(?!juce_recommended_)juce_\w+' }
                      else { '(?<![\w:])(?!juce_recommended_)juce_\w+' }
            foreach ($m in [regex]::Matches($inside.Value, $linked)) {
                Add-Violation $rel $text ($inside.Index + $m.Index) "links JUCE module $($m.Value); link omega-core or omega-juce"
            }
        }
        # A definition command takes the bare name; anywhere else it is a definition only as a -D flag or in such a property.
        $sets = $name -match 'compile_definitions$|^add_definitions$' -or
                ($name -match '^set_.*propert(y|ies)$' -and $inside.Value -match '\bCOMPILE_(DEFINITIONS|OPTIONS|FLAGS)\b')
        $pattern = if ($sets) { '(?<![\w{])(?:[-/]D)?(JUCE_\w+)' } else { '(?<!\w)[-/]D(JUCE_\w+)' }
        foreach ($m in [regex]::Matches($inside.Value, $pattern)) {
            if ($isPluginHelper -and $m.Groups[1].Value -ceq 'JUCE_MODULE_AVAILABLE_juce_audio_plugin_client') { continue }
            Add-Violation $rel $text ($inside.Index + $m.Index) "sets $($m.Groups[1].Value); JUCE's settings are in omega-core/CMakeLists.txt only"
        }
    }
}

# Rule 3, in omega-core and every product's Source.
$sourceRoots = @(Join-Path $repoRoot 'omega-core') + @($folders | ForEach-Object { Join-Path $_.FullName 'Source' } | Where-Object { Test-Path -LiteralPath $_ })
$sources = @($sourceRoots | ForEach-Object { Get-ChildItem -LiteralPath $_ -Recurse -File } | Where-Object { $_.Extension -in '.h', '.hpp', '.cpp', '.inl', '.in' })
$programOnly = [regex] '\b(JUCE_STANDALONE_APPLICATION|OMEGA_BUILD_\w+|OmegaBuildStamp\.h)\b'
foreach ($f in $sources) {
    $text = [System.IO.File]::ReadAllText($f.FullName)
    if (-not $programOnly.IsMatch($text)) { continue }
    $text = Remove-Comment $text $cppComment
    foreach ($m in $programOnly.Matches($text)) {
        Add-Violation (Get-RelativePath $f) $text $m.Index "uses $($m.Value); ask omega::buildVersion() or ProductInfo"
    }
}

foreach ($v in $violations) { Write-Host "  $v" }
$status = if ($violations.Count -eq 0) { 'PASS' } else { 'FAIL' }
Write-Host "check-shared-code: $status ($($cmakeFiles.Count) CMake files, $($sources.Count) source files, $($violations.Count) violation(s))"
if ($violations.Count -gt 0) { exit 1 }
exit 0
